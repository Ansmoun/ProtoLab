// ganim_cal3d.cpp — Backend C++ de ganim_cal3d.h (wrapper sobre Cal3D).
//
// Este archivo es C++ y vive detrás de la fachada C ganim_cal3d.h.
// El resto del motor no necesita saber que Cal3D es C++.

#include "ganim_cal3d.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "cal3d/loader.h"
#include "cal3d/coreskeleton.h"
#include "cal3d/coreanimation.h"
#include "cal3d/corebone.h"
#include "cal3d/error.h"

// Estado global (simple, un solo skeleton/animación a la vez)
static cal3d::CalCoreSkeletonPtr g_skeleton = nullptr;
static cal3d::CalCoreAnimationPtr g_animation = nullptr;
static char g_lastError[256] = {0};

static void setError(const char* msg) {
  std::strncpy(g_lastError, msg, sizeof(g_lastError) - 1);
  g_lastError[sizeof(g_lastError) - 1] = '\0';
}

static void setCal3DError() {
  std::strncpy(g_lastError,
               cal3d::CalError::getLastErrorDescription().c_str(),
               sizeof(g_lastError) - 1);
  g_lastError[sizeof(g_lastError) - 1] = '\0';
}

extern "C" {

int GAN_Cal3D_LoadSkeleton(const char* path) {
  if (!path) { setError("path es NULL"); return GAN_CAL3D_ERR_FILE; }

  // Libera el skeleton anterior (RefPtr se destruye automáticamente)
  g_skeleton = nullptr;

  // Usar función XML directa (loadCoreSkeleton tiene issue con extensión)
  g_skeleton = cal3d::CalLoader::loadXmlCoreSkeletonFromFile(path);
  if (!g_skeleton) {
    setCal3DError();
    return GAN_CAL3D_ERR_FORMAT;
  }
  setError("");
  return GAN_CAL3D_OK;
}

int GAN_Cal3D_GetBoneCount(void) {
  return g_skeleton ? (int)g_skeleton->getNumCoreBones() : -1;
}

const char* GAN_Cal3D_GetBoneName(int index) {
  if (!g_skeleton || index < 0 || index >= (int)g_skeleton->getNumCoreBones())
    return nullptr;
  cal3d::CalCoreBone* bone = g_skeleton->getCoreBone(index);
  if (!bone) return nullptr;
  // Retornar el nombre (el string vive en el bone)
  return bone->getName().c_str();
}

void GAN_Cal3D_FreeSkeleton(void) {
  g_skeleton = nullptr;  // RefPtr se destruye automáticamente
}

int GAN_Cal3D_LoadAnimation(const char* path) {
  if (!path) { setError("path es NULL"); return GAN_CAL3D_ERR_FILE; }

  // Libera la animación anterior
  g_animation = nullptr;

  // Usar función XML directa
  g_animation = cal3d::CalLoader::loadXmlCoreAnimation(path, g_skeleton.get());
  if (!g_animation) {
    setCal3DError();
    return GAN_CAL3D_ERR_FORMAT;
  }
  setError("");
  return GAN_CAL3D_OK;
}

int GAN_Cal3D_GetTrackCount(void) {
  return g_animation ? (int)g_animation->getTrackCount() : -1;
}

float GAN_Cal3D_GetDuration(void) {
  return g_animation ? (float)g_animation->getDuration() : 0.0f;
}

const char* GAN_Cal3D_GetAnimationName(void) {
  if (!g_animation) return nullptr;
  return g_animation->getName().c_str();
}

void GAN_Cal3D_FreeAnimation(void) {
  g_animation = nullptr;  // RefPtr se destruye automáticamente
}

bool GAN_Cal3D_Compatible(void) {
  if (!g_skeleton || !g_animation) return false;
  return g_skeleton->getNumCoreBones() == g_animation->getTrackCount();
}

const char* GAN_Cal3D_GetLastError(void) {
  return g_lastError;
}

} // extern "C"
