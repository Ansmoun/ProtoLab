// ganim_ozz.cpp — Backend C++ de ganim_ozz.h (wrapper sobre ozz-animation).
//
// Este archivo es C++ y vive detrás de la fachada C ganim_ozz.h.
// El resto del motor no necesita saber que ozz es C++.

#include "ganim_ozz.h"

#include <cstdio>
#include <cstring>

#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ozz/base/io/archive.h"
#include "ozz/base/io/stream.h"

// Estado global (simple, un solo skeleton/animación a la vez)
static ozz::animation::Skeleton* g_skeleton = nullptr;
static ozz::animation::Animation* g_animation = nullptr;
static char g_lastError[256] = {0};

static void setError(const char* msg) {
  std::strncpy(g_lastError, msg, sizeof(g_lastError) - 1);
  g_lastError[sizeof(g_lastError) - 1] = '\0';
}

extern "C" {

int GAN_Ozz_LoadSkeleton(const char* path) {
  if (!path) { setError("path es NULL"); return GAN_OZZ_ERR_FILE; }

  // Liberar skeleton anterior si existe
  if (g_skeleton) { delete g_skeleton; g_skeleton = nullptr; }

  g_skeleton = new ozz::animation::Skeleton();
  ozz::io::File file(path, "rb");
  if (!file.opened()) {
    setError("No se pudo abrir el archivo skeleton");
    delete g_skeleton; g_skeleton = nullptr;
    return GAN_OZZ_ERR_FILE;
  }
  ozz::io::IArchive archive(&file);
  if (!archive.TestTag<ozz::animation::Skeleton>()) {
    setError("El archivo no es un skeleton ozz válido");
    delete g_skeleton; g_skeleton = nullptr;
    return GAN_OZZ_ERR_FORMAT;
  }
  archive >> *g_skeleton;
  setError("");
  return GAN_OZZ_OK;
}

int GAN_Ozz_GetBoneCount(void) {
  return g_skeleton ? g_skeleton->num_joints() : -1;
}

const char* GAN_Ozz_GetBoneName(int index) {
  if (!g_skeleton || index < 0 || index >= g_skeleton->num_joints()) return nullptr;
  auto names = g_skeleton->joint_names();
  return names[index];
}

int GAN_Ozz_GetBoneParent(int index) {
  if (!g_skeleton || index < 0 || index >= g_skeleton->num_joints()) return -1;
  auto parents = g_skeleton->joint_parents();
  return (int)parents[index];
}

void GAN_Ozz_FreeSkeleton(void) {
  if (g_skeleton) { delete g_skeleton; g_skeleton = nullptr; }
}

int GAN_Ozz_LoadAnimation(const char* path) {
  if (!path) { setError("path es NULL"); return GAN_OZZ_ERR_FILE; }

  if (g_animation) { delete g_animation; g_animation = nullptr; }

  g_animation = new ozz::animation::Animation();
  ozz::io::File file(path, "rb");
  if (!file.opened()) {
    setError("No se pudo abrir el archivo animación");
    delete g_animation; g_animation = nullptr;
    return GAN_OZZ_ERR_FILE;
  }
  ozz::io::IArchive archive(&file);
  if (!archive.TestTag<ozz::animation::Animation>()) {
    setError("El archivo no es una animación ozz válida");
    delete g_animation; g_animation = nullptr;
    return GAN_OZZ_ERR_FORMAT;
  }
  archive >> *g_animation;
  setError("");
  return GAN_OZZ_OK;
}

int GAN_Ozz_GetTrackCount(void) {
  return g_animation ? g_animation->num_tracks() : -1;
}

float GAN_Ozz_GetDuration(void) {
  return g_animation ? g_animation->duration() : 0.0f;
}

void GAN_Ozz_FreeAnimation(void) {
  if (g_animation) { delete g_animation; g_animation = nullptr; }
}

bool GAN_Ozz_Compatible(void) {
  if (!g_skeleton || !g_animation) return false;
  return g_skeleton->num_joints() == g_animation->num_tracks();
}

const char* GAN_Ozz_GetLastError(void) {
  return g_lastError;
}

} // extern "C"
