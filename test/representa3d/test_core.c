/* test_core.c — oraculo de Representacion 3D (7): determinista, con numeros. */
#define _POSIX_C_SOURCE 199309L
#include "../../modules/representa3d/src/rlr3.h"
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <time.h>

static int g_pass = 0, g_fail = 0;
#define CHECK(cond, name, fmt, ...) do { \
    if (cond) { g_pass++; printf("  PASS %-50s " fmt "\n", name, ##__VA_ARGS__); } \
    else      { g_fail++; printf("  FAIL %-50s " fmt "\n", name, ##__VA_ARGS__); } \
} while (0)

int main(void) {
    printf("== Representacion 3D (7): oraculo del nucleo ==\n");

    /* ---------- 1. terreno 8x8: alturas mapeadas y posiciones ---------- */
    float h8[64];
    for (int j = 0; j < 8; j++)
        for (int i = 0; i < 8; i++)
            h8[j*8+i] = (i == 4 && j == 4) ? 1.0f : 0.0f;   /* pin central */
    int id;
    {
        RLR3_Init(1);
        RLR3_TerrainCfg cfg = { .heightScale = 10.0f, .gridStep = 1.0f, .step = 1 };
        id = RLR3_TerrainFromHeight(h8, 8, 8, &cfg);
        CHECK(id >= 0, "terreno 8x8 generado", "id=%d", id);
        int cnt = 0;
        const float *v = RLR3_MeshVerts(id, &cnt);
        CHECK(cnt == 64, "64 vertices (LOD 1)", "n=%d", cnt);
        int k44 = 4*8+4;
        CHECK(fabsf(v[k44*3+1] - 10.0f) < 1e-5f,
              "altura mapeada: 1.0 * scale 10 = 10", "y=%.3f", v[k44*3+1]);
        CHECK(fabsf(v[k44*3+0] - 4.0f) < 1e-5f && fabsf(v[k44*3+2] - 4.0f) < 1e-5f,
              "posicion XZ = indice * gridStep", "x=%.1f z=%.1f",
              v[k44*3], v[k44*3+2]);
        /* normal del pin apunta inclinada hacia fuera (y<1), llano -> (0,1,0) */
        const float *n = RLR3_MeshNormals(id);
        int k00 = 0;
        CHECK(fabsf(n[k00*3+1] - 1.0f) < 1e-5f && fabsf(n[k00*3]) < 1e-6f,
              "normal en llano = (0,1,0)", "n=(%.3f,%.3f,%.3f)",
              n[k00*3], n[k00*3+1], n[k00*3+2]);
        int k34 = 4*8+3;   /* vertice en la ladera del pin */
        CHECK(n[k34*3+1] < 0.99f && n[k34*3+1] > 0.0f,
              "normal en pendiente inclinada (y<1)", "y=%.4f", n[k34*3+1]);
    }

    /* ---------- 2. LOD: step 2 reduce la rejilla a la mitad ---------- */
    {
        RLR3_SetLOD(id, 2);
        int gw = 0, gh = 0, cnt = 0;
        RLR3_MeshGrid(id, &gw, &gh);
        RLR3_MeshVerts(id, &cnt);
        CHECK(gw == 4 && gh == 4 && cnt == 16,
              "LOD 2: rejilla 8->4 (16 verts)", "grid=%dx%d n=%d", gw, gh, cnt);
        const float *v = RLR3_MeshVerts(id, &cnt);
        int k22 = 2*4+2;   /* centra en (4,4) del origen */
        CHECK(fabsf(v[k22*3+1] - 10.0f) < 1e-5f,
              "LOD conserva el pin central", "y=%.3f", v[k22*3+1]);
        RLR3_SetLOD(id, 4);
        RLR3_MeshGrid(id, &gw, &gh);
        CHECK(gw == 2 && gh == 2, "LOD 4: rejilla 2x2", "%dx%d", gw, gh);
    }

    /* ---------- 3. desde bytes (imagen grayscale = datos) ---------- */
    {
        RLR3_Init(1);
        uint8_t ramp[4*4] = { 0, 64, 128, 255,
                              0, 64, 128, 255,
                              0, 64, 128, 255,
                              0, 64, 128, 255 };
        RLR3_TerrainCfg cfg = { .heightScale = 1.0f, .gridStep = 1.0f, .step = 1 };
        int idb = RLR3_TerrainFromBytes(ramp, 4, 4, &cfg);
        int cnt = 0;
        const float *v = RLR3_MeshVerts(idb, &cnt);
        CHECK(idb >= 0 && cnt == 16, "terreno desde BYTES generado", "n=%d", cnt);
        CHECK(fabsf(v[(0*4+3)*3+1] - 1.0f) < 1e-5f,
              "byte 255 -> altura 1.0", "y=%.4f", v[(0*4+3)*3+1]);
        CHECK(fabsf(v[0*3+1]) < 1e-6f, "byte 0 -> altura 0", "y=%.4f", v[1]);
    }

    /* ---------- 4. ruta: pasa por los waypoints y es suave ---------- */
    {
        RLR3_Init(1);
        float wp[3*4] = { 0,0,0,  10,0,0,  10,0,10,  0,0,10 };
        int ir = RLR3_AddRoute(wp, 4, 64);
        CHECK(ir >= 0, "ruta Catmull-Rom 4 wp -> 64 pts", "id=%d", ir);
        int cnt = 0;
        const float *p = RLR3_RoutePts(ir, &cnt);
        CHECK(cnt == 64, "64 puntos remuestreados", "n=%d", cnt);
        /* t=0 cae en el waypoint 0 EXACTO (Catmull-Rom interpolante) */
        CHECK(fabsf(p[0]) < 1e-5f && fabsf(p[2]) < 1e-5f,
              "inicio = waypoint 0", "(%.4f, %.4f)", p[0], p[2]);
        CHECK(fabsf(p[63*3] - 0.0f) < 1e-5f && fabsf(p[63*3+2] - 10.0f) < 1e-5f,
              "fin = waypoint 3", "(%.4f, %.4f)", p[63*3], p[63*3+2]);
        /* determinismo */
        RLR3_Init(1);
        int ir2 = RLR3_AddRoute(wp, 4, 64);
        const float *p2 = RLR3_RoutePts(ir2, &cnt);
        CHECK(memcmp(p, p2, sizeof(float)*3*64) == 0,
              "determinismo: misma ruta = mismos puntos", "");
    }

    /* ---------- 5. presupuesto ---------- */
    {
        RLR3_Init(1);
        static float h64[64*64];
        for (int j = 0; j < 64; j++)
            for (int i = 0; i < 64; i++)
                h64[j*64+i] = 0.5f + 0.5f*sinf(i*0.3f)*cosf(j*0.2f);
        RLR3_TerrainCfg cfg = { .heightScale = 5.0f, .gridStep = 1.0f, .step = 1 };
        RLR3_TerrainFromHeight(h64, 64, 64, &cfg);
        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 500; i++) { RLR3_SetLOD(0, 1); }
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double msT = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6) / 500.0;
        CHECK(msT <= 0.05, "presupuesto: terreno 64x64 regenerado <= 0.05 ms",
              "%.5f ms", msT);
        float wp[3*64];
        for (int i = 0; i < 64; i++) {
            wp[i*3] = i * 2.0f; wp[i*3+1] = 0; wp[i*3+2] = sinf(i) * 5.0f;
        }
        clock_gettime(CLOCK_MONOTONIC, &t0);
        for (int i = 0; i < 500; i++) RLR3_AddRoute(wp, 64, 512);
        clock_gettime(CLOCK_MONOTONIC, &t1);
        double msR = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6) / 500.0;
        CHECK(msR <= 0.05, "presupuesto: ruta 64 wp -> 512 pts <= 0.05 ms",
              "%.5f ms", msR);
        RLR3_Init(1);
    }

    /* ---------- 6. limites ---------- */
    {
        RLR3_Init(1);
        RLR3_TerrainCfg cfg = { 1, 1, 1 };
        static float big[4100];
        CHECK(RLR3_TerrainFromHeight(big, 130, 130, &cfg) == -1,
              "rechaza terreno > buffers (130x130=16900 verts)", "");
        int last = -1;
        for (int i = 0; i < RLR3_MAX_ROUTES; i++) last = RLR3_AddRoute(big, 4, 8);
        CHECK(last == RLR3_MAX_ROUTES-1 && RLR3_AddRoute(big, 4, 8) == -1,
              "sin malloc: rechaza ruta extra", "");
        CHECK(RLR3_MeshVerts(RLR3_MAX_MESHES+1, 0) == 0, "verts fuera de rango seguro", "");
        CHECK(RLR3_RoutePts(RLR3_MAX_ROUTES+1, 0) == 0, "ruta fuera de rango segura", "");
        RLR3_SetLOD(RLR3_MAX_MESHES+1, 2);
        CHECK(1, "operaciones fuera de rango no crashean", "");
        RLR3_Shutdown();
        RLR3_SetLOD(0, 2);
        RLR3_MeshVerts(0, 0);
        CHECK(1, "shutdown: operaciones post-shutdown no crashean", "");
    }

    /* ---------- indices de triangulos (v0.2) ---------- */
    {
        static float hIdx[64 * 64];
        for (int j = 0; j < 64; j++)
            for (int i = 0; i < 64; i++)
                hIdx[j * 64 + i] = 0.5f + 0.5f * sinf(i * 0.3f) * cosf(j * 0.2f);
        RLR3_Init(1);
        RLR3_TerrainCfg cfg = { .heightScale = 10.0f, .gridStep = 1.0f, .step = 1 };
        int id = RLR3_TerrainFromHeight(hIdx, 64, 64, &cfg);
        CHECK(id >= 0, "indices: terreno 64x64 creado", "id=%d", id);

        int gw = 0, gh = 0;
        RLR3_MeshGrid(id, &gw, &gh);
        const uint32_t *ix = 0;
        int ni = RLR3_MeshIndices(id, &ix);
        CHECK(ni == 6 * (gw - 1) * (gh - 1),
              "indices: 6*(gw-1)*(gh-1)", "ni=%d grid=%dx%d", ni, gw, gh);
        CHECK(ix != 0, "indices: buffer no NULL", "");

        /* todos los indices dentro de rango; cada vertice referenciado */
        int cnt = 0;
        RLR3_MeshVerts(id, &cnt);
        int inRange = 1;
        static uint8_t seenBig[16384];
        memset(seenBig, 0, sizeof(seenBig));
        for (int i = 0; i < ni; i++) {
            if (ix[i] >= (uint32_t)cnt) { inRange = 0; break; }
            seenBig[ix[i]] = 1;
        }
        int covered = 1;
        for (int i = 0; i < cnt; i++) if (!seenBig[i]) { covered = 0; break; }
        CHECK(inRange, "indices: todos dentro de [0,vertCount)", "");
        CHECK(covered, "indices: los 4096 vertices referenciados (sin islas)", "");

        /* winding CCW visto desde +Y: normal del tri x producto cruz +Y */
        const float *v = RLR3_MeshVerts(id, &cnt);
        int up = 1;
        for (int i = 0; i + 2 < ni; i += 3) {
            float ax=v[ix[i]*3], ay=v[ix[i]*3+1], az=v[ix[i]*3+2];
            float bx=v[ix[i+1]*3], by=v[ix[i+1]*3+1], bz=v[ix[i+1]*3+2];
            float cx=v[ix[i+2]*3], cy=v[ix[i+2]*3+1], cz=v[ix[i+2]*3+2];
            float e1x=bx-ax, e1y=by-ay, e1z=bz-az;
            float e2x=cx-ax, e2y=cy-ay, e2z=cz-az;
            float ny = e1z*e2x - e1x*e2z;   /* componente Y del cross */
            if (ny <= 0) { up = 0; break; }
        }
        CHECK(up, "indices: winding CCW (normal +Y en TODOS los tris)", "");

        /* determinismo: reconstruir = mismos bytes */
        int id2 = RLR3_TerrainFromHeight(hIdx, 64, 64, &cfg);
        const uint32_t *ix2 = 0;
        int ni2 = RLR3_MeshIndices(id2, &ix2);
        CHECK(ni2 == ni && memcmp(ix, ix2, (size_t)ni * 4) == 0,
              "indices: reconstruccion bit a bit", "");

        /* SetLOD regenera: 64x64 step 2 -> rejilla 32x32 */
        RLR3_SetLOD(id, 2);
        RLR3_MeshGrid(id, &gw, &gh);
        ni = RLR3_MeshIndices(id, &ix);
        CHECK(ni == 6 * (gw - 1) * (gh - 1) && gw == 32 && ni == 5766,
              "indices: SetLOD regenera el index buffer", "ni=%d gw=%d", ni, gw);

        /* honestidad: id invalido / NULL */
        CHECK(RLR3_MeshIndices(-1, &ix) == -1 &&
              RLR3_MeshIndices(RLR3_MAX_MESHES + 1, &ix) == -1,
              "indices: id invalido rechazado", "");

        /* presupuesto: construir indices 32x32 <= 0.2 ms */
        struct timespec t0, t1;
        double best = 1e9;
        RLR3_TerrainCfg c32 = { 5.0f, 1.0f, 1 };
        int id32 = RLR3_TerrainFromHeight(hIdx, 32, 32, &c32);
        (void)id32;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLR3_SetLOD(id32, 1);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.2, "presupuesto: rebuild con indices 32x32 <= 0.2 ms",
              "%.4f ms (min de 10)", best);

        RLR3_Shutdown();
    }

    /* ---------- columnas voxel (Comanche) ---------- */
    {
        static float hv[64 * 64];
        for (int j = 0; j < 64; j++)
            for (int i = 0; i < 64; i++)
                hv[j * 64 + i] = 0.5f + 0.5f * sinf(i * 0.3f) * cosf(j * 0.2f);
        RLR3_Init(1);
        RLR3_TerrainCfg cfg = { .heightScale = 10.0f, .gridStep = 1.0f, .step = 1 };
        int id = RLR3_TerrainFromHeight(hv, 64, 64, &cfg);
        CHECK(id >= 0, "voxel: terreno listo", "id=%d", id);

        static uint8_t vb[320 * 200 * 4];
        memset(vb, 0, sizeof(vb));
        RLR3_VoxelRender(id, vb, 320, 200, 32.0f, 2.0f, 30.0f, 0.0f, 1.2f);

        /* todo el buffer con alpha 255 (sin basura) */
        int alphaOk = 1;
        for (int i = 3; i < 320 * 200 * 4; i += 4)
            if (vb[i] != 255) { alphaOk = 0; break; }
        CHECK(alphaOk, "voxel: buffer completo escrito (alpha=255)", "");

        /* cielo arriba, tierra abajo: la fila 10 difiere de la fila 190 */
        int skyDiff = memcmp(&vb[(size_t)10 * 320 * 4], &vb[(size_t)190 * 320 * 4], 320 * 4) != 0;
        CHECK(skyDiff, "voxel: cielo arriba y terreno abajo (render real)", "");

        /* determinismo bit a bit */
        static uint8_t vb2[320 * 200 * 4];
        RLR3_VoxelRender(id, vb2, 320, 200, 32.0f, 2.0f, 30.0f, 0.0f, 1.2f);
        CHECK(memcmp(vb, vb2, sizeof(vb)) == 0,
              "voxel: mismo encuadre = mismos bytes", "");

        /* camera height distinta = render distinto */
        RLR3_VoxelRender(id, vb2, 320, 200, 32.0f, 2.0f, 80.0f, 0.0f, 1.2f);
        CHECK(memcmp(vb, vb2, sizeof(vb)) != 0,
              "voxel: otra altura de camara = otra vista", "");

        /* honestidad: id invalido / tamano fuera de rango no escriben */
        static uint8_t guard[16];
        memset(guard, 0xAB, sizeof(guard));
        RLR3_VoxelRender(-1, guard, 8, 8, 0, 0, 10, 0, 1.0f);
        RLR3_VoxelRender(id, guard, 700, 8, 0, 0, 10, 0, 1.0f);
        RLR3_VoxelRender(id, 0, 320, 200, 0, 0, 10, 0, 1.0f);
        CHECK(guard[0] == 0xAB && guard[15] == 0xAB,
              "voxel: id invalido/tamano grande/NULL sin escribir", "");

        /* presupuesto: 320x200 <= 4 ms */
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLR3_VoxelRender(id, vb, 320, 200, 32.0f, 2.0f, 30.0f, 0.0f, 1.2f);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 4.0, "presupuesto: voxel 320x200 <= 4 ms",
              "%.4f ms (min de 10)", best);

        RLR3_Shutdown();
    }

    /* ---------- chunks + LOD geomorfico (v0.4) ---------- */
    {
        /* heightmap 64x64: altura = (x + y) / 128 */
        enum { HW = 64, HH = 64 };
        static float hmap[HW * HH];
        for (int j = 0; j < HH; j++)
            for (int i = 0; i < HW; i++)
                hmap[j * HW + i] = (float)(i + j) / 128.0f;
        RLR3_TerrainCfg cfg = { 10.0f, 1.0f, 1 };

        int n = RLR3_ChunkedTerrain(hmap, HW, HH, &cfg, 32);
        CHECK(n == 4, "chunks: 64x64 con size 32 = 4 chunks", "n=%d", n);
        CHECK(RLR3_ChunkCount() == 4, "chunks: count consistente", "");

        int gw = 0, gh = 0, vc = 0;
        RLR3_ChunkGrid(0, &gw, &gh);
        RLR3_ChunkVerts(0, &vc);
        CHECK(gw == 32 && gh == 32 && vc == 1024,
              "chunks: chunk 0 = rejilla 32x32 (1024 verts)",
              "%dx%d v=%d", gw, gh, vc);

        /* orden fila-por-fila: chunk 2 = (cx=0, cy=1) -> primer vertice
         * en (0,32) con altura (0+32)/128*10 = 2.5; chunk 3 = (32,32) */
        const float *v2 = RLR3_ChunkVerts(2, &vc);
        CHECK(fabsf(v2[0] - 0.0f) < 1e-3f && fabsf(v2[1] - 2.5f) < 1e-3f &&
              fabsf(v2[2] - 32.0f) < 1e-3f,
              "chunks: coords globales preservadas (offset)",
              "x=%.1f y=%.1f z=%.1f", v2[0], v2[1], v2[2]);
        const float *v3 = RLR3_ChunkVerts(3, &vc);
        CHECK(fabsf(v3[0] - 32.0f) < 1e-3f && fabsf(v3[1] - 5.0f) < 1e-3f,
              "chunks: chunk 3 empieza en (32,32) h=(64/128)*10",
              "x=%.1f y=%.1f", v3[0], v3[1]);

        const uint32_t *idx = 0;
        int ic = RLR3_ChunkIndices(0, &idx);
        CHECK(ic == 6 * 31 * 31 && idx != 0,
              "chunks: indices 2 tri por celda", "n=%d", ic);

        /* LOD por distancia: camara cerca del chunk 0 (centro ~16,16) */
        RLR3_ChunkLOD(16.0f, 16.0f, 1, 4, 24.0f, 80.0f);
        CHECK(RLR3_ChunkStep(0) == 1, "chunks: LOD near = step 1",
              "step=%d", RLR3_ChunkStep(0));
        /* chunk 3 (centro ~47.5,47.5): d=44.5 -> t=0.366 -> step 1+(int)(3*.366)=2 */
        CHECK(RLR3_ChunkStep(3) == 2, "chunks: banda media = step interpolado",
              "step=%d", RLR3_ChunkStep(3));
        /* camara lejana: TODOS en step 4; rejilla (32-1)/4+1 = 8 */
        RLR3_ChunkLOD(500.0f, 500.0f, 1, 4, 24.0f, 80.0f);
        CHECK(RLR3_ChunkStep(0) == 4 && RLR3_ChunkStep(3) == 4,
              "chunks: LOD far = step 4", "s0=%d s3=%d",
              RLR3_ChunkStep(0), RLR3_ChunkStep(3));
        RLR3_ChunkGrid(0, &gw, &gh);
        CHECK(gw == 8 && gh == 8, "chunks: step 4 = rejilla 8x8",
              "%dx%d", gw, gh);
        RLR3_ChunkLOD(16.0f, 16.0f, 1, 4, 24.0f, 80.0f);

        /* llamada repetida sin mover camara = sin cambios (bit a bit) */
        const float *va = RLR3_ChunkVerts(0, &vc);
        static float snap[32 * 32 * 3];
        memcpy(snap, va, sizeof(snap));
        RLR3_ChunkLOD(16.0f, 16.0f, 1, 4, 24.0f, 80.0f);
        const float *vb = RLR3_ChunkVerts(0, &vc);
        CHECK(memcmp(snap, vb, sizeof(snap)) == 0,
              "chunks: LOD repetido sin cambios = identidad bit a bit", "");

        /* volver a near: rebuild correcto al regresar */
        RLR3_ChunkLOD(200.0f, 200.0f, 1, 4, 24.0f, 80.0f);
        RLR3_ChunkLOD(16.0f, 16.0f, 1, 4, 24.0f, 80.0f);
        CHECK(RLR3_ChunkStep(0) == 1 && RLR3_ChunkStep(3) == 2,
              "chunks: volver a near reconstruye (y recalcula la banda media)",
              "s0=%d s3=%d", RLR3_ChunkStep(0), RLR3_ChunkStep(3));

        /* honestidad: ids invalidos, chunkSize recortado, heightmap malo */
        CHECK(RLR3_ChunkVerts(-1, &vc) == 0 && RLR3_ChunkVerts(99, &vc) == 0 &&
              RLR3_ChunkStep(-1) == -1 && RLR3_ChunkGrid(99, &gw, &gh) == -1 &&
              RLR3_ChunkIndices(99, &idx) == -1,
              "chunks: ids invalidos honestos", "");
        CHECK(RLR3_ChunkedTerrain(0, HW, HH, &cfg, 32) == -1,
              "chunks: heights NULL rechazado", "");
        CHECK(RLR3_ChunkedTerrain(hmap, HW, HH, 0, 32) == -1,
              "chunks: cfg NULL rechazado", "");
        CHECK(RLR3_ChunkedTerrain(hmap, HW, HH, &cfg, 4) == 64,
              "chunks: chunkSize 4 se recorta a 8 -> 8x8 = 64 chunks",
              "n=%d", RLR3_ChunkedTerrain(hmap, HW, HH, &cfg, 4));
        CHECK(RLR3_ChunkedTerrain(hmap, 40, 40, &cfg, 32) == 4,
              "chunks: borde recortado (40x40 con size 32 = 4 chunks)",
              "n=%d", RLR3_ChunkedTerrain(hmap, 40, 40, &cfg, 32));
        int gw2 = 0, gh2 = 0;
        RLR3_ChunkGrid(3, &gw2, &gh2);
        CHECK(gw2 == 8 && gh2 == 8,
              "chunks: chunk de borde 40x40 = 8x8 (recortado)", "%dx%d", gw2, gh2);

        /* presupuesto: 128x128 con size 32 = 16 chunks; LOD que reconstruye
         * todos <= 2 ms; LOD sin cambios <= 0.1 ms */
        static float big[128 * 128];
        for (int j = 0; j < 128; j++)
            for (int i = 0; i < 128; i++)
                big[j * 128 + i] = (float)((i * 7 + j * 13) % 64) / 64.0f;
        int nb = RLR3_ChunkedTerrain(big, 128, 128, &cfg, 32);
        CHECK(nb == 16, "chunks: 128x128 = 16 chunks", "n=%d", nb);
        struct timespec t0, t1;
        double best = 1e9;
        for (int r = 0; r < 5; r++) {
            RLR3_ChunkLOD(1.0f, 1.0f, 1, 8, 30.0f, 300.0f);  /* fuerza cambios */
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLR3_ChunkLOD(1.0f, 1.0f, 1, 4, 30.0f, 300.0f);
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 2.0, "presupuesto: LOD con rebuild de 16 chunks <= 2 ms",
              "%.4f ms (min de 5)", best);
        best = 1e9;
        for (int r = 0; r < 10; r++) {
            clock_gettime(CLOCK_MONOTONIC, &t0);
            RLR3_ChunkLOD(1.0f, 1.0f, 1, 4, 30.0f, 300.0f);  /* sin cambios */
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ms = ((t1.tv_sec-t0.tv_sec)*1e3 + (t1.tv_nsec-t0.tv_nsec)/1e6);
            if (ms < best) best = ms;
        }
        CHECK(best <= 0.1, "presupuesto: LOD sin cambios <= 0.1 ms",
              "%.5f ms (min de 10)", best);

        RLR3_Shutdown();
    }

    /* ---- heightmap procedural (ronda 3 admin: heightmaps maduros) ---- */
    {
        CHECK(RLR3_Init(77) == 0, "proc: init", "%s", "ok");
        float hs[64 * 64];
        int r = RLR3_HeightmapProcedural(hs, 64, 64, 10.0f, 8.0f, 6.0f, 4, 0, 42u);
        CHECK(r == 0, "proc: genera 64x64 sin error", "r=%d", r);
        float mn = 1e9f, mx = -1e9f;
        for (int i = 0; i < 64 * 64; i++) {
            if (hs[i] < mn) mn = hs[i];
            if (hs[i] > mx) mx = hs[i];
        }
        CHECK(mn >= 2.0f && mx <= 18.0f, "proc: alturas dentro de base±amp",
              "[%.2f, %.2f]", mn, mx);
        CHECK(mx - mn > 1.0f, "proc: relieve no plano", "rango=%.2f", mx - mn);
        float hs2[64 * 64];
        RLR3_HeightmapProcedural(hs2, 64, 64, 10.0f, 8.0f, 6.0f, 4, 0, 42u);
        CHECK(memcmp(hs, hs2, sizeof hs) == 0,
              "proc: determinista bit a bit (misma semilla)", "%s", "ok");
        RLR3_HeightmapProcedural(hs2, 64, 64, 10.0f, 8.0f, 6.0f, 4, 0, 43u);
        CHECK(memcmp(hs, hs2, sizeof hs) != 0,
              "proc: semilla distinta cambia el mapa", "%s", "ok");
        CHECK(RLR3_HeightmapProcedural(0, 8, 8, 0, 1, 4, 2, 0, 1u) == -1,
              "proc: puntero nulo rechazado", "%s", "ok");
        CHECK(RLR3_HeightmapProcedural(hs, 8, 8, 0, 1, 0.5f, 2, 0, 1u) == -1,
              "proc: frecuencia < 1 rechazada", "%s", "ok");
        {
            RLR3_TerrainCfg cfg = { 1.0f, 2.0f, 2, -63.0f, -63.0f };
            int mid = RLR3_TerrainFromHeight(hs, 64, 64, &cfg);
            CHECK(mid >= 0, "proc: terreno generado desde heightmap procedural",
                  "meshId=%d", mid);
            const uint32_t *idx = 0;
            int ni = RLR3_MeshIndices(mid, &idx);
            CHECK(ni > 0 && idx != 0, "proc: indices presentes", "ni=%d", ni);
        }
        RLR3_Shutdown();
    }

    printf("\n== %d PASS / %d FAIL ==\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
