/* gsave — oráculo del módulo 13. Sin ventana, sin dependencias.
 *
 * Puerta de entrada a main (regla del laboratorio): suite de checks +
 * golden determinista (el CRC32 de archivo completo de un dataset canónico
 * es una CONSTANTE: el formato es byte-exacto; si cambia a propósito, se
 * regenera con `make golden-update` y se declara en ESTADO.md).
 *
 * Uso:  build/test_gsave              -> suite completa + golden
 *       build/test_gsave --golden     -> imprime solo el CRC actual
 *       build/test_gsave --golden-update -> regenera tests/golden.h
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#include "gsave.h"
#include "golden.h"

static int g_pass;
static int g_fail;

#define CHECK(cond)                                                        \
    do {                                                                   \
        if (cond) {                                                        \
            g_pass++;                                                      \
        } else {                                                           \
            g_fail++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);         \
        }                                                                  \
    } while (0)

#define WORKDIR "/tmp/gsave_oracle"
#define PATH1 WORKDIR "/partida.bin"

static void rm_rf_workdir(void) {
    char cmd[256];
    snprintf(cmd, sizeof cmd, "rm -rf %s", WORKDIR);
    if (system(cmd) != 0) {
        /* sin trabajo previo que limpiar: ok */
    }
    mkdir(WORKDIR, 0755);
}

static long file_size(const char* path) {
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    return (long)st.st_size;
}

static uint8_t* slurp(const char* path, uint32_t* len) {
    FILE* f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    if (sz <= 0) {
        fclose(f);
        return NULL;
    }
    uint8_t* buf = malloc((size_t)sz);
    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (rd != (size_t)sz) {
        free(buf);
        return NULL;
    }
    *len = (uint32_t)sz;
    return buf;
}

static void poke(const char* path, uint32_t off, uint8_t val) {
    FILE* f = fopen(path, "r+b");
    if (!f) return;
    fseek(f, (long)off, SEEK_SET);
    fwrite(&val, 1, 1, f);
    fclose(f);
}

static void truncate_file(const char* path, long newLen) {
    truncate(path, newLen); /* unistd: simula el corte de luz a mitad de escritura */
}

/* ------------------------------------------------------------------ */
/* Golden: dataset canónico byte-exacto                                */
/* ------------------------------------------------------------------ */

static void build_canonical(void) {
    GSv_Clear();
    GSv_SetInt("nivel", 7);
    GSv_SetInt("puntos", 123456789);
    GSv_SetFloat("volumen", 0.75);
    GSv_SetBool("pantalla_completa", true);
    GSv_SetString("jugador", "BRAVO");
    static const uint8_t icono[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    GSv_SetBytes("icono", icono, 8);
    struct {
        uint32_t oro;
        uint16_t etapa;
    } progreso;
    progreso.oro = 900;
    progreso.etapa = 2;
    GSv_PutBlock("progreso", 2, &progreso, sizeof progreso);
}

static uint32_t canonical_crc(void) {
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    cfg.integrity = GSV_INTEGRITY_CRC32;
    if (GSv_Init(&cfg) != GSV_OK) return 0;
    build_canonical();
    if (GSv_Commit() != GSV_OK) return 0;
    uint32_t len = 0;
    uint8_t* buf = slurp(PATH1, &len);
    uint32_t crc = buf ? GSv_Crc32(buf, len) : 0;
    free(buf);
    GSv_Shutdown();
    return crc;
}

/* ------------------------------------------------------------------ */
/* Secciones del oráculo                                               */
/* ------------------------------------------------------------------ */

static void test_crc32(void) {
    /* vector conocido del CRC32 IEEE: "123456789" -> 0xCBF43926 */
    CHECK(GSv_Crc32("123456789", 9) == 0xCBF43926u);
    CHECK(GSv_Crc32("", 0) == 0x00000000u);
}

static void test_kv_roundtrip(void) {
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    GSv_Init(&cfg);
    GSv_Clear();
    CHECK(GSv_SetInt("nivel", 42) == GSV_OK);
    CHECK(GSv_GetInt("nivel", 0) == 42);
    CHECK(GSv_GetInt("inexistente", 99) == 99);
    CHECK(GSv_SetFloat("volumen", 0.5) == GSV_OK);
    CHECK(GSv_GetFloat("volumen", 1.0) == 0.5);
    CHECK(GSv_SetBool("vsync", true) == GSV_OK);
    CHECK(GSv_GetBool("vsync", false) == true);
    CHECK(GSv_SetString("jugador", "BRAVO") == GSV_OK);
    CHECK(strcmp(GSv_GetString("jugador", "?"), "BRAVO") == 0);
    CHECK(GSv_GetString("nadie", NULL) == NULL);
    static const uint8_t datos[5] = {9, 8, 7, 6, 5};
    CHECK(GSv_SetBytes("blob", datos, 5) == GSV_OK);
    uint8_t out[8];
    memset(out, 0, sizeof out);
    CHECK(GSv_GetBytes("blob", out, sizeof out) == 5);
    CHECK(memcmp(out, datos, 5) == 0);
    CHECK(GSv_GetBytes("blob", out, 2) == 0); /* no cabe -> 0, honesto */
    CHECK(GSv_HasKey("nivel"));
    CHECK(!GSv_HasKey("nada"));
    CHECK(GSv_GetKind("nivel") == GSV_KIND_I64);
    CHECK(GSv_GetKind("nadie") == GSV_KIND_NONE);
    CHECK(GSv_KeyCount() == 5);
    GSv_DeleteKey("blob");
    CHECK(!GSv_HasKey("blob"));
    CHECK(GSv_KeyCount() == 4);
    /* getter con tipo equivocado -> defecto (documentado) */
    CHECK(GSv_GetInt("jugador", -1) == -1);
    GSv_Shutdown();
}

static void test_persistencia(void) {
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    GSv_Init(&cfg);
    GSv_Clear();
    GSv_SetInt("nivel", 13);
    GSv_SetString("sala", "forja");
    CHECK(GSv_Commit() == GSV_OK);
    CHECK(!GSv_IsDirty());
    CHECK(file_size(PATH1) > 20); /* cabecera de 20 bytes + entradas */
    GSv_Shutdown();

    /* nueva sesión: el archivo de antes se recupera */
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_OK);
    CHECK(GSv_GetInt("nivel", 0) == 13);
    CHECK(strcmp(GSv_GetString("sala", "?"), "forja") == 0);
    GSv_Shutdown();

    /* primera partida: sin archivo */
    remove(PATH1);
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_ERR_NO_ARCHIVE);
    CHECK(GSv_KeyCount() == 0);
    GSv_Shutdown();
}

static void test_atomicidad_corrupcion(void) {
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    cfg.integrity = GSV_INTEGRITY_CRC32;
    GSv_Init(&cfg);
    GSv_Clear();
    GSv_SetInt("oro", 500);
    GSv_Commit();
    GSv_Shutdown();

    /* corrupción de un byte del medio: la carga DEBE rechazar */
    uint32_t len = 0;
    uint8_t* buf = slurp(PATH1, &len);
    CHECK(buf && len > 20);
    poke(PATH1, len / 2, (uint8_t)(buf[len / 2] ^ 0xFF));
    free(buf);
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_ERR_CORRUPT);
    CHECK(GSv_KeyCount() == 0); /* nunca se presenta media carga como buena */
    GSv_Shutdown();

    /* truncado (corte de luz a mitad de escritura): rechazado */
    truncate_file(PATH1, 10);
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_ERR_CORRUPT);
    GSv_Shutdown();
}

static void test_espejo_recuperacion(void) {
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    cfg.integrity = GSV_INTEGRITY_MIRROR;
    GSv_Init(&cfg);
    GSv_Clear();
    GSv_SetInt("oro", 500);
    CHECK(GSv_Commit() == GSV_OK); /* commit 1 */
    GSv_SetInt("oro", 900);
    CHECK(GSv_Commit() == GSV_OK); /* commit 2: el .bak queda con 500 */
    GSv_Shutdown();

    /* "corte de luz": el principal queda corrupto, el espejo es bueno */
    uint32_t len = 0;
    uint8_t* buf = slurp(PATH1, &len);
    CHECK(buf != NULL);
    poke(PATH1, 4, (uint8_t)(buf[4] ^ 0x40)); /* rompe la versión de formato */
    free(buf);
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_OK); /* recuperación automática */
    CHECK(GSv_GetInt("oro", 0) == 500); /* la última copia buena */
    CHECK(GSv_GetStats()->recoveries == 1);
    GSv_Shutdown();

    /* el principal quedó reparado con el espejo */
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_OK);
    CHECK(GSv_GetInt("oro", 0) == 500);
    CHECK(GSv_GetStats()->recoveries == 0);
    GSv_Shutdown();

    /* ventana entre renombres: principal AUSENTE, espejo vivo */
    remove(PATH1);
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_OK);
    CHECK(GSv_GetInt("oro", 0) == 500);
    CHECK(GSv_GetStats()->recoveries == 1);
    GSv_Shutdown();

    /* principal Y espejo corruptos: error limpio, contenedor vacío */
    poke(PATH1, 0, 'X');
    char bak[256];
    snprintf(bak, sizeof bak, "%s.bak", PATH1);
    FILE* f = fopen(bak, "wb");
    if (f) {
        fputs("basura", f);
        fclose(f);
    }
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_ERR_CORRUPT);
    CHECK(GSv_KeyCount() == 0);
    GSv_Shutdown();
}

static GSvResult mig_v1_a_v2(GSvReader* in, GSvWriter* out) {
    /* v1: u32 puntos | v2: u32 puntos + u16 vidas (defecto 3) */
    uint32_t puntos = 0;
    GSvResult r = GSv_ReadU32(in, &puntos);
    if (r != GSV_OK) return r;
    GSv_WriteU32(out, puntos);
    GSv_WriteU16(out, 3);
    return GSV_OK;
}

static GSvResult mig_v2_a_v3(GSvReader* in, GSvWriter* out) {
    /* v2: u32 puntos + u16 vidas | v3: cadena nombre al final */
    uint32_t puntos = 0;
    uint16_t vidas = 0;
    GSvResult r = GSv_ReadU32(in, &puntos);
    if (r != GSV_OK) return r;
    r = GSv_ReadU16(in, &vidas);
    if (r != GSV_OK) return r;
    GSv_WriteU32(out, puntos);
    GSv_WriteU16(out, vidas);
    GSv_WriteStr(out, "sin_nombre");
    return GSV_OK;
}

static void test_migraciones(void) {
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    GSv_Init(&cfg);
    GSv_Clear();

    /* partidas viejas SIN migradores registrados: el bloque queda en v1 */
    struct {
        uint32_t puntos;
    } viejo = {77};
    GSv_PutBlock("campeonato", 1, &viejo, sizeof viejo);
    GSv_Commit();
    GSv_Shutdown();

    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_OK);
    uint16_t ver = 0;
    uint32_t blen = 0;
    const void* blk = GSv_GetBlock("campeonato", &ver, &blen);
    CHECK(blk && ver == 1 && blen == 4);
    GSv_Shutdown();

    /* ahora con la cadena registrada v1->v2->v3: se aplica al cargar */
    GSv_Init(&cfg);
    CHECK(GSv_RegisterMigration("campeonato", 1, mig_v1_a_v2) == GSV_OK);
    CHECK(GSv_RegisterMigration("campeonato", 2, mig_v2_a_v3) == GSV_OK);
    CHECK(GSv_Load() == GSV_OK);
    blk = GSv_GetBlock("campeonato", &ver, &blen);
    CHECK(blk && ver == 3);
    CHECK(blen == 4u + 2u + 4u + (uint32_t)strlen("sin_nombre"));
    GSvReader r;
    r.data = (const uint8_t*)blk;
    r.len = blen;
    r.pos = 0;
    uint32_t puntos = 0;
    uint16_t vidas = 0;
    char nombre[32] = {0};
    CHECK(GSv_ReadU32(&r, &puntos) == GSV_OK && puntos == 77);
    CHECK(GSv_ReadU16(&r, &vidas) == GSV_OK && vidas == 3);
    CHECK(GSv_ReadStr(&r, nombre, sizeof nombre) == GSV_OK);
    CHECK(strcmp(nombre, "sin_nombre") == 0);
    CHECK(GSv_GetStats()->migrations == 2);
    GSv_Commit(); /* el bloque ya persiste en v3 */
    GSv_Shutdown();

    GSv_Init(&cfg);
    GSv_RegisterMigration("campeonato", 1, mig_v1_a_v2);
    GSv_RegisterMigration("campeonato", 2, mig_v2_a_v3);
    CHECK(GSv_Load() == GSV_OK);
    blk = GSv_GetBlock("campeonato", &ver, &blen);
    CHECK(blk && ver == 3);
    CHECK(GSv_GetStats()->migrations == 0); /* ya no hay nada que migrar */
    GSv_Shutdown();
}

static void test_presupuestos(void) {
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    cfg.maxBlocks = 2;
    cfg.maxBytes = 64;
    GSv_Init(&cfg);
    GSv_Clear();
    CHECK(GSv_SetInt("a", 1) == GSV_OK);
    CHECK(GSv_SetInt("b", 2) == GSV_OK);
    CHECK(GSv_SetInt("c", 3) == GSV_ERR_FULL); /* pool de 2 agotado */
    CHECK(GSv_KeyCount() == 2);
    CHECK(GSv_SetBytes("grande",
                       "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"
                       "xxxxxxxxxx",
                       60) == GSV_ERR_FULL); /* arena de 64 agotada */
    /* nombre inválido -> error explícito, nunca silencio */
    CHECK(GSv_SetInt("", 1) == GSV_ERR_ARG);
    {
        char largo[64];
        memset(largo, 'x', sizeof largo);
        largo[sizeof largo - 1] = 0;
        CHECK(GSv_SetInt(largo, 1) == GSV_ERR_ARG);
    }
    GSv_Shutdown();
}

static void test_autosave(void) {
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    cfg.autosaveMs = 100;
    GSv_Init(&cfg);
    GSv_Clear();
    GSv_SetInt("tick", 1);
    CHECK(GSv_IsDirty());
    uint32_t saves0 = GSv_GetStats()->saves;
    CHECK(!GSv_Tick(0.05f)); /* 50 ms < 100 ms: no escribe */
    CHECK(GSv_GetStats()->saves == saves0);
    CHECK(GSv_Tick(0.06f)); /* acumulado 110 ms: escribe */
    CHECK(GSv_GetStats()->saves == saves0 + 1);
    CHECK(!GSv_IsDirty());
    /* flag limpio: coste cero, nunca escribe */
    CHECK(!GSv_Tick(10.0f));
    CHECK(GSv_GetStats()->saves == saves0 + 1);
    GSv_Shutdown();
}

static void test_stream_primitivas(void) {
    /* escritura: U8/U16/U32/U64/F64/Str/Bytes al writer, lectura simétrica
     * acotada del reader (migradores), CRC consistente */
    GSvWriter* w = GSv_WriterCreate();
    CHECK(w != NULL);
    CHECK(GSv_WriteU8(w, 0xAB) == GSV_OK);
    CHECK(GSv_WriteU16(w, 0xCAFE) == GSV_OK);
    CHECK(GSv_WriteU32(w, 0xDEADBEEFu) == GSV_OK);
    CHECK(GSv_WriteU64(w, 0x0123456789ABCDEFull) == GSV_OK);
    CHECK(GSv_WriteF64(w, 3.5) == GSV_OK);
    CHECK(GSv_WriteStr(w, "hola") == GSV_OK);
    const uint8_t crudos[3] = {1, 2, 3};
    CHECK(GSv_WriteBytes(w, crudos, 3) == GSV_OK);
    uint32_t len = 0;
    const uint8_t* data = GSv_WriterData(w, &len);
    CHECK(data != NULL && len > 0);
    CHECK(GSv_Crc32(data, len) == GSv_Crc32(data, len));

    GSvReader r;
    r.data = data;
    r.len = len;
    r.pos = 0;
    uint8_t u8; uint16_t u16; uint32_t u32; uint64_t u64; double f64;
    CHECK(GSv_ReadU8(&r, &u8) == GSV_OK && u8 == 0xAB);
    CHECK(GSv_ReadU16(&r, &u16) == GSV_OK && u16 == 0xCAFE);
    CHECK(GSv_ReadU32(&r, &u32) == GSV_OK && u32 == 0xDEADBEEFu);
    CHECK(GSv_ReadU64(&r, &u64) == GSV_OK && u64 == 0x0123456789ABCDEFull);
    CHECK(GSv_ReadF64(&r, &f64) == GSV_OK && f64 == 3.5);
    char buf[8];
    CHECK(GSv_ReadStr(&r, buf, sizeof buf) == GSV_OK &&
          strcmp(buf, "hola") == 0);
    uint8_t eco[3];
    CHECK(GSv_ReadBytes(&r, eco, 3) == GSV_OK &&
          eco[0] == 1 && eco[1] == 2 && eco[2] == 3);
    uint8_t extra; /* lectura PASADO el final: error limpio, no crasheo */
    CHECK(GSv_ReadU8(&r, &extra) != GSV_OK);
    GSv_WriterFree(w);
}

static void test_iteracion_defrag(void) {
    /* Fase 3 del roadmap: iteración en orden de inserción + defrag a lo
     * vivo exacto, con coste medido. */
    GSvConfig cfg = {0};
    cfg.path = PATH1;
    cfg.maxBlocks = 300;
    GSv_Init(&cfg);
    GSv_Clear();
    CHECK(GSv_SetInt("alfa", 1) == GSV_OK);
    CHECK(GSv_SetInt("beta", 2) == GSV_OK);
    CHECK(GSv_SetString("gamma", "tres") == GSV_OK);
    CHECK(GSv_KeyCount() == 3);
    CHECK(strcmp(GSv_KeyAt(0), "alfa") == 0);
    CHECK(strcmp(GSv_KeyAt(1), "beta") == 0);
    CHECK(strcmp(GSv_KeyAt(2), "gamma") == 0);
    CHECK(GSv_KeyAt(3) == NULL);   /* fuera de rango: NULL, no crasheo */
    CHECK(GSv_KeyAt(-1) == NULL);
    GSv_DeleteKey("beta");
    CHECK(strcmp(GSv_KeyAt(0), "alfa") == 0);   /* orden estable al borrar */
    CHECK(strcmp(GSv_KeyAt(1), "gamma") == 0);
    CHECK(GSv_KeyAt(2) == NULL);

    /* muertos: crecer el valor reasigna (arena bump deja el bloque viejo),
     * borrar deja el bloque entero */
    CHECK(GSv_SetString("gamma", "tres-ceros-crecido") == GSV_OK);
    GSv_DeleteKey("alfa");
    const GSvStats* st = GSv_GetStats();
    uint32_t antes = st->bytes;
    uint32_t vivo = (uint32_t)strlen("tres-ceros-crecido") + 1u; /* + NUL */
    CHECK(antes > vivo);           /* hay bytes muertos que reclamar */
    uint32_t reclamados = 0;
    bool dirtyAntes = GSv_IsDirty();
    CHECK(GSv_Defrag(&reclamados) == GSV_OK);
    CHECK(st->bytes == vivo);      /* aceptación: lo vivo EXACTO */
    CHECK(reclamados == antes - vivo);
    CHECK(strcmp(GSv_GetString("gamma", "?"), "tres-ceros-crecido") == 0);
    CHECK(GSv_KeyCount() == 1 && strcmp(GSv_KeyAt(0), "gamma") == 0);
    CHECK(GSv_IsDirty() == dirtyAntes); /* el defrag no toca el flag */

    /* coste O(bytes) medido: 128 KB con mitad muerta */
    GSv_DeleteKey("gamma");
    for (int i = 0; i < 256; i++) {
        char nombre[16];
        snprintf(nombre, sizeof nombre, "t%d", i);
        uint8_t blob[512];
        memset(blob, (uint8_t)i, sizeof blob);
        CHECK(GSv_SetBytes(nombre, blob, sizeof blob) == GSV_OK);
    }
    for (int i = 0; i < 128; i++) {
        char nombre[16];
        snprintf(nombre, sizeof nombre, "t%d", 2 * i);
        GSv_DeleteKey(nombre);
    }
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    CHECK(GSv_Defrag(NULL) == GSV_OK);
    clock_gettime(CLOCK_MONOTONIC, &t1);
    long ns = (long)(t1.tv_sec - t0.tv_sec) * 1000000000L +
              (t1.tv_nsec - t0.tv_nsec);
    printf("defrag: %u bytes vivos en %ld ns (%ld ns/KB)\n",
           st->bytes, ns, ns * 1024 / (long)(st->bytes ? st->bytes : 1));
    CHECK(st->bytes == 128u * 512u);
    GSv_Shutdown();
}

static void test_golden_determinista(void) {
    uint32_t crc = canonical_crc();
    CHECK(crc != 0);
    /* el mismo dataset dos veces -> bytes idénticos */
    uint32_t crc2 = canonical_crc();
    CHECK(crc2 == crc);
    if (g_fail == 0) {
        if (crc == GSV_GOLDEN_CRC) {
            g_pass++;
            printf("golden determinista: CRC32 archivo = 0x%08X (esperado)\n",
                   crc);
        } else {
            g_fail++;
            printf(
                "GOLDEN DISTINTO: 0x%08X != 0x%08X. Si el cambio de formato "
                "es INTENCIONAL, regenera con `make golden-update` y decláralo "
                "en ESTADO.md. Si no: regresión.\n",
                crc, GSV_GOLDEN_CRC);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Secciones nuevas (v0.2): compresión y formato v1 legado             */
/* ------------------------------------------------------------------ */

static void put_u64_local(uint8_t* p, uint64_t v) {
    for (int i = 0; i < 8; i++) p[i] = (uint8_t)((v >> (8 * i)) & 0xFF);
}

static void put_u32_local(uint8_t* p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)((v >> 8) & 0xFF);
    p[2] = (uint8_t)((v >> 16) & 0xFF);
    p[3] = (uint8_t)((v >> 24) & 0xFF);
}

static void test_compresion(void) {
    /* dataset con runs largos (mapa/tilemap de la era): RLE debe ganar */
    static uint8_t mapa[2048];
    for (int i = 0; i < 2048; i++) mapa[i] = (uint8_t)((i / 64) & 0xFF);

    GSvConfig cfg = {0};
    cfg.path = PATH1;
    cfg.integrity = GSV_INTEGRITY_CRC32;
    GSv_Init(&cfg); /* NONE por defecto */
    GSv_Clear();
    GSv_SetBytes("mapa", mapa, sizeof mapa);
    GSv_Commit();
    long sinComprimir = file_size(PATH1);
    GSv_Shutdown();

    cfg.compress = GSV_COMPRESS_RLE;
    GSv_Init(&cfg);
    GSv_Clear();
    GSv_SetBytes("mapa", mapa, sizeof mapa);
    GSv_Commit();
    long comprimido = file_size(PATH1);
    printf("      RLE: %ld -> %ld bytes (%.1f%%)\n", sinComprimir, comprimido,
           100.0 * comprimido / sinComprimir);
    CHECK(comprimido < sinComprimir / 2); /* runs de 64: gana de sobra */
    GSv_Shutdown();

    /* transparente: al cargar, los bytes vivos son los crudos */
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_OK);
    uint8_t out[2048];
    CHECK(GSv_GetBytes("mapa", out, sizeof out) == sizeof mapa);
    CHECK(memcmp(out, mapa, sizeof mapa) == 0);
    GSv_Shutdown();

    /* dataset que RLE NO gana (aleatorio): se guarda crudo y no rompe */
    static uint8_t ruido[512];
    uint32_t semilla = 12345;
    for (int i = 0; i < 512; i++) {
        semilla = semilla * 1103515245u + 12345u;
        ruido[i] = (uint8_t)(semilla >> 16);
    }
    GSv_Init(&cfg);
    GSv_Clear();
    GSv_SetBytes("ruido", ruido, sizeof ruido);
    CHECK(GSv_Commit() == GSV_OK); /* sin GSV_ERR_FULL ni expansión tóxica */
    GSv_Shutdown();
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_OK);
    CHECK(GSv_GetBytes("ruido", out, sizeof out) == sizeof ruido);
    CHECK(memcmp(out, ruido, sizeof ruido) == 0);
    GSv_Shutdown();
}

static void test_formato_v1_legado(void) {
    /* un archivo GSV1 v1 construido A MANO se sigue leyendo (migración de
     * formato: nunca se descarta un save viejo) */
    uint8_t payload[128];
    uint32_t pos = 0;
    payload[pos++] = 5; /* nameLen */
    payload[pos++] = GSV_KIND_I64;
    payload[pos++] = 0;
    payload[pos++] = 0; /* version u16 = 0 */
    payload[pos++] = 8;
    payload[pos++] = 0;
    payload[pos++] = 0;
    payload[pos++] = 0; /* len = 8 */
    memcpy(payload + pos, "nivel", 5);
    pos += 5;
    put_u64_local(payload + pos, 33);
    pos += 8;

    uint8_t archivo[20 + 128];
    memcpy(archivo, "GSV1", 4);
    archivo[4] = 1;
    archivo[5] = 0; /* fmt = 1 */
    archivo[6] = 1;
    archivo[7] = 0; /* flags CRC */
    archivo[8] = archivo[9] = archivo[10] = archivo[11] = 0;
    put_u32_local(archivo + 12, pos);
    put_u32_local(archivo + 16, 1); /* 1 entrada */
    memcpy(archivo + 20, payload, pos);
    uint32_t total = 20u + pos;
    put_u32_local(archivo + 8, GSv_Crc32(archivo, total));

    FILE* f = fopen(PATH1, "wb");
    CHECK(f != NULL);
    fwrite(archivo, 1, total, f);
    fclose(f);

    GSvConfig cfg = {0};
    cfg.path = PATH1;
    GSv_Init(&cfg);
    CHECK(GSv_Load() == GSV_OK);
    CHECK(GSv_GetInt("nivel", -1) == 33);
    GSv_Shutdown();
}

/* ------------------------------------------------------------------ */

static void print_usage(void) {
    printf("uso: test_gsave [--golden | --golden-update]\n");
}

int main(int argc, char** argv) {
    if (argc > 2) {
        print_usage();
        return 2;
    }
    if (argc == 2) {
        rm_rf_workdir();
        GSvConfig cfg = {0};
        cfg.path = PATH1;
        cfg.integrity = GSV_INTEGRITY_CRC32;
        if (GSv_Init(&cfg) != GSV_OK) return 1;
        build_canonical();
        if (GSv_Commit() != GSV_OK) return 1;
        GSv_Shutdown();
        uint32_t flen = 0;
        uint8_t* buf = slurp(PATH1, &flen);
        if (!buf) return 1;
        uint32_t c = GSv_Crc32(buf, flen);
        free(buf);
        if (strcmp(argv[1], "--golden") == 0) {
            printf("0x%08X\n", c);
            return 0;
        }
        if (strcmp(argv[1], "--golden-update") == 0) {
            printf("0x%08X\n", c);
            FILE* g = fopen("tests/golden.h", "w");
            if (!g) return 1;
            fprintf(g,
                    "/* golden determinista de gsave (regenerado con `make "
                    "golden-update`; un cambio AQUI es un cambio de formato y "
                    "se declara en ESTADO.md) */\n"
                    "#define GSV_GOLDEN_CRC 0x%08Xu\n",
                    c);
            fclose(g);
            return 0;
        }
        print_usage();
        return 2;
    }

    rm_rf_workdir();
    test_crc32();
    test_kv_roundtrip();
    test_persistencia();
    test_atomicidad_corrupcion();
    test_espejo_recuperacion();
    test_migraciones();
    test_presupuestos();
    test_autosave();
    test_compresion();
    test_formato_v1_legado();
    test_iteracion_defrag();
    test_stream_primitivas();
    test_golden_determinista();

    printf("gsave oráculo: %d/%d checks ok\n", g_pass, g_pass + g_fail);
    return g_fail == 0 ? 0 : 1;
}
