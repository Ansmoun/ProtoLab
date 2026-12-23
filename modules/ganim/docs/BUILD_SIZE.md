# Yükleyiciler ve Animasyon Motorları — Mimari ve Boyut Analizi

## Yükleyici Routing (Minimum Fonksiyonel Yol)

```
GLB / VRM / VRMA  → cgltf          (hafif, tek header, 204K)
FBX               → ufbx           (zorunlu, AssetKit kapsamıyor, 1.4M)
OBJ / DAE / STL   → AssetKit       (ağır yol, 2.5M)
PLY / 3MF         → AssetKit
```

**tinyobjloader-c kaldırıldı** — AssetKit OBJ+MTL'i kapsıyor, redundancy elimine edildi.

## C++ İzolasyonu (C API Façade)

```
Motor kodu (C)
    │
    ▼
ganim_ozz.h / ganim_cal3d.h     ← C API (pure C headers)
    │
    ▼
ganim_ozz.cpp / ganim_cal3d.cpp ← C++ backends (gizli)
    │
    ▼
ozz-animation / Cal3D           ← C++ kütüphaneleri
```

Motor kodu asla C++ header include etmez. Port yapmak istersen sadece
backend'i (`ganim_ozz.cpp`) yeniden yazarsın — rester motor dokunmaz.

## Binary Boyutları

### Vendor Kütüphaneler (kaynak + derlenmiş)

| Kütüphane | Kaynak | Derlenmiş | Not |
|-----------|--------|-----------|-----|
| ufbx | 1.4M | ~1.1M (demo) | Single-file C |
| cgltf | 204K | 132K (demo) | Single header C99 |
| AssetKit | 2.5M | 2.2M (.so) | Shared library |
| ozz-animation | 1.5M | 232K (.a total) | C++17, 3 static libs |
| Cal3D | 5.5M | 5.0M (.a) | C++11, 1 static lib |

### Demo Binariés

| Demo | Boyut | Bağlı kütüphaneler |
|------|-------|-------------------|
| demo_ufbx | 1.1M | ufbx |
| demo_cgltf | 132K | cgltf |
| demo_assetkit | 16K | libassetkit.so (dinamik, 2.2M ayrı) |
| demo_ozz | 60K | ozz (statik) |
| demo_cal3d | 984K | Cal3D (statik) |
| demo_ganim_capi | 1.1M | ozz + Cal3D (statik, birlikte) |

## Önemli Gözlemler

1. **Cal3D en ağır** — 5.0M `.a`, demo 984K. Ozz'e göre ~20x daha büyük.
   Cal3D'i sadece legacy format ihtiyaç varsa tut.

2. **ozz-animation hafif** — Toplam 232K `.a`, demo 60K. C++17'e rağmen
   çok optimize.

3. **AssetKit dinamik** — Demo sadece 16K ama `.so` 2.2M. Statik link
   istersen demo ~2.3M olur.

4. **C API façade overhead'ı ihmal edilebilir** — `demo_ganim_capi` (1.1M)
   = ozz (60K) + Cal3D (984K) + wrapper overhead (~100K).

## Önerilen Minimum Set

För ein schlankes Engine-Build:

```
GLB/VRM:  cgltf          (204K)
FBX:      ufbx           (1.4M)
Anim:     ozz            (232K)  ← Cal3D weglassen wenn nicht nötig
```

Total: ~1.8M statt ~9M mit allem.
