// demo_cal3d.cpp — Demo de carga de skeletons y animaciones usando Cal3D.
//
// Cal3D es una librería C++ de animación esquelética 3D.
// Soporta: skeletons (.xsf XML), animaciones (.xaf XML), modelos (.xrf XML).
//
// Compilar (desde modules/ganim/):
//   g++ -std=c++11 -I vendor/cal3d/include src/demo_cal3d.cpp \
//       vendor/cal3d/lib/libcal3d.a \
//       -o build/demo_cal3d
//
// Ejecutar:
//   ./build/demo_cal3d <ruta/a/skeleton.xsf> <ruta/a/animacion.xaf>

#include <cstdio>
#include <string>

#include "cal3d/cal3d.h"
#include "cal3d/loader.h"
#include "cal3d/coreskeleton.h"
#include "cal3d/coreanimation.h"
#include "cal3d/corebone.h"

int main(int argc, char** argv) {
  if (argc < 3) {
    printf("Uso: %s <skeleton.xsf> <animacion.xaf>\n", argv[0]);
    return 1;
  }

  const char* skeleton_path = argv[1];
  const char* anim_path = argv[2];

  printf("=== Cal3D Demo ===\n\n");
  printf("Cargando skeleton: %s\n", skeleton_path);
  printf("Cargando animación: %s\n\n", anim_path);

  // Cargar skeleton (usar función XML directa)
  cal3d::CalCoreSkeletonPtr skeleton = cal3d::CalLoader::loadXmlCoreSkeletonFromFile(skeleton_path);
  if (!skeleton) {
    printf("Error: no se pudo cargar el skeleton\n");
    printf("  Razón: %s\n", cal3d::CalError::getLastErrorDescription().c_str());
    return 1;
  }

  unsigned int num_bones = skeleton->getNumCoreBones();
  printf("Skeleton cargado:\n");
  printf("  Bone count: %u\n", num_bones);

  // Listar bones
  printf("  Bones:\n");
  for (unsigned int i = 0; i < num_bones; ++i) {
    cal3d::CalCoreBone* bone = skeleton->getCoreBone(i);
    if (bone) {
      printf("    [%u]: %s\n", i, bone->getName().c_str());
    }
  }
  printf("\n");

  // Cargar animación (usar función XML directa)
  cal3d::CalCoreAnimationPtr animation = cal3d::CalLoader::loadXmlCoreAnimation(anim_path, skeleton.get());
  if (!animation) {
    printf("Error: no se pudo cargar la animación\n");
    printf("  Razón: %s\n", cal3d::CalError::getLastErrorDescription().c_str());
    return 1;
  }

  printf("Animación cargada:\n");
  printf("  Nombre: %s\n", animation->getName().c_str());
  printf("  Duration: %.3f s\n", animation->getDuration());
  printf("  Track count: %u\n\n", animation->getTrackCount());

  // Validar compatibilidad
  if (num_bones != animation->getTrackCount()) {
    printf("ADVERTENCIA: skeleton (%u bones) y animación (%u tracks) no coinciden\n",
           num_bones, animation->getTrackCount());
  } else {
    printf("Compatibilidad: OK (%u bones = %u tracks)\n",
           num_bones, animation->getTrackCount());
  }

  printf("\n=== Demo completada ===\n");
  return 0;
}
