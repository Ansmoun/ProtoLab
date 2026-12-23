// demo_ozz.cc — Demo de carga de skeletons y animaciones usando ozz-animation.
//
// ozz-animation es una librería C++17 de animación esquelética.
// Soporta: skeletons, animaciones, sampling, blending, IK.
//
// Compilar (desde modules/ganim/):
//   g++ -std=c++17 -I vendor/ozz/include src/demo_ozz.cc \
//       vendor/ozz/lib/libozz_animation_r.a \
//       vendor/ozz/lib/libozz_base_r.a \
//       -o build/demo_ozz
//
// Ejecutar:
//   ./build/demo_ozz <ruta/a/skeleton.ozz> <ruta/a/animation.ozz>

#include <cstdio>
#include <cstring>

#include "ozz/animation/runtime/animation.h"
#include "ozz/animation/runtime/skeleton.h"
#include "ozz/base/io/archive.h"
#include "ozz/base/io/stream.h"
#include "ozz/base/log.h"

int main(int argc, char** argv) {
  if (argc < 3) {
    printf("Uso: %s <skeleton.ozz> <animation.ozz>\n", argv[0]);
    return 1;
  }

  const char* skeleton_path = argv[1];
  const char* anim_path = argv[2];

  printf("=== ozz-animation Demo ===\n\n");
  printf("Cargando skeleton: %s\n", skeleton_path);
  printf("Cargando animación: %s\n\n", anim_path);

  // Cargar skeleton
  ozz::animation::Skeleton skeleton;
  {
    ozz::io::File file(skeleton_path, "rb");
    if (!file.opened()) {
      printf("Error: no se pudo abrir %s\n", skeleton_path);
      return 1;
    }
    ozz::io::IArchive archive(&file);
    if (!archive.TestTag<ozz::animation::Skeleton>()) {
      printf("Error: archivo no es un skeleton válido\n");
      return 1;
    }
    archive >> skeleton;
  }

  printf("Skeleton cargado:\n");
  printf("  Joints: %d\n", skeleton.num_joints());

  // Listar joints
  auto names = skeleton.joint_names();
  auto parents = skeleton.joint_parents();
  printf("  Joints:\n");
  for (int i = 0; i < skeleton.num_joints(); ++i) {
    printf("    [%d]: %s (parent: %d)\n",
           i, names[i], (int)parents[i]);
  }
  printf("\n");

  // Cargar animación
  ozz::animation::Animation animation;
  {
    ozz::io::File file(anim_path, "rb");
    if (!file.opened()) {
      printf("Error: no se pudo abrir %s\n", anim_path);
      return 1;
    }
    ozz::io::IArchive archive(&file);
    if (!archive.TestTag<ozz::animation::Animation>()) {
      printf("Error: archivo no es una animación válida\n");
      return 1;
    }
    archive >> animation;
  }

  printf("Animación cargada:\n");
  printf("  Tracks: %d\n", animation.num_tracks());
  printf("  Duration: %.3f s\n", animation.duration());
  printf("  SOA tracks: %d\n\n", animation.num_soa_tracks());

  // Validar compatibilidad
  if (skeleton.num_joints() != animation.num_tracks()) {
    printf("ADVERTENCIA: skeleton (%d joints) y animación (%d tracks) no coinciden\n",
           skeleton.num_joints(), animation.num_tracks());
  } else {
    printf("Compatibilidad: OK (%d joints = %d tracks)\n",
           skeleton.num_joints(), animation.num_tracks());
  }

  printf("\n=== Demo completada ===\n");
  return 0;
}
