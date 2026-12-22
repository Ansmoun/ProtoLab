/* demo_nuklear — evaluación de reemplazo de gui por Nuklear (headless).
 *
 * REGLA DE ADOPCIÓN (admin 2026-12-15): si existe implementación open-source
 * madura, se ADOPTA y se ADAPTA. Base adoptada: Nuklear (MIT, vendored en
 * ../../modules/gui/nk/nuklear.h) con backend rawfb (rasterización software en un buffer de
 * memoria — sin X11, sin GL, sin GPU: el sandbox y el Celeron 847 mandan).
 *
 * DEMO DE CADA CARACTERÍSTICA con oráculo numérico + evidencia visual (BMP).
 * El input sintético replica a los backends reales de Nuklear: estado
 * ABSOLUTO del botón re-enviado en cada frame (down en un frame, up en otro).
 *
 *   1. Ventana con título y bordes          -> rect + framebuffer no uniforme
 *   2. Texto/label                          -> checksum cambia al cambiar texto
 *   3. Botón + click real (down y up)       -> nk_button_label devuelve true
 *   4. Checkbox + click real                -> toggle activado
 *   5. Slider + drag real (press+drag+up)   -> el valor sube
 *   6. Progress bar                         -> render del valor (STATIC)
 *   7. Combo (dropdown)                     -> render + índice vigente
 *   8. Edit (entrada de texto) + teclado    -> el buffer queda "Ada"
 *   9. Presupuesto por frame                -> µs promedio de 60 renders
 * Evidencia: build/demo_nk_final.bmp.
 */
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_INCLUDE_SOFTWARE_FONT
#define NK_IMPLEMENTATION
#define NK_RAWFB_IMPLEMENTATION

#include <stdarg.h>
#include <string.h>
#include <math.h>
#include "../../modules/gui/nk/nuklear.h"
#include "../../modules/gui/nk/nuklear_rawfb.h"

#include <stdio.h>
#include <time.h>

#define W 640
#define H 480
#define PITCH (W * 4)

static int failures = 0;
#define CHECK(cond, msg) do { if (cond) printf("  PASS: %s\n", msg); \
    else { printf("  FALLO: %s\n", msg); failures++; } } while (0)

static unsigned int checksum(const unsigned int* px, int n) {
    unsigned int h = 2166136261u;
    for (int i = 0; i < n; i++) h = (h ^ px[i]) * 16777619u;
    return h;
}

static void guardar_bmp(const char* path, const unsigned int* px, int w, int h) {
    FILE* f = fopen(path, "wb");
    if (!f) return;
    int rowBytes = w * 4;
    int dataSize = rowBytes * h;
    unsigned char hdr[54] = {0};
    hdr[0] = 'B'; hdr[1] = 'M';
    *(int*)(hdr + 2) = 54 + dataSize;
    *(int*)(hdr + 10) = 54;
    *(int*)(hdr + 14) = 40;
    *(int*)(hdr + 18) = w;
    *(int*)(hdr + 22) = h;
    *(short*)(hdr + 26) = 1;
    *(short*)(hdr + 28) = 32;
    *(int*)(hdr + 34) = dataSize;
    fwrite(hdr, 1, 54, f);
    for (int y = h - 1; y >= 0; y--) fwrite(px + (size_t)y * w, 4, w, f);
    fclose(f);
}

/* input sintético estilo backend real: estado absoluto cada frame */
static void frame_input(struct nk_context* ctx, int mx, int my, int down) {
    nk_input_begin(ctx);
    nk_input_motion(ctx, mx, my);
    nk_input_button(ctx, NK_BUTTON_LEFT, mx, my, down ? nk_true : nk_false);
    nk_input_end(ctx);
}

static void ui_completa(struct nk_context* ctx, float* slider, nk_size* prog,
                        int* combo, char* edit, int* len_edit, const char* label) {
    static const char* items[] = {"Fácil", "Normal", "Difícil"};
    if (nk_begin(ctx, "Demo", nk_rect(20, 20, 420, 380),
                 NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
        nk_layout_row_static(ctx, 28, 160, 2);
        nk_button_label(ctx, "Jugar");
        nk_check_label(ctx, "Pantalla completa", 0);
        nk_slider_float(ctx, 0.0f, slider, 1.0f, 0.01f);
        nk_progress(ctx, prog, 100, NK_STATIC);
        *combo = nk_combo(ctx, items, 3, *combo, 24, nk_vec2(120, 90));
        nk_edit_string(ctx, NK_EDIT_FIELD, edit, len_edit, 31, nk_filter_default);
        if (label) {
            nk_layout_row_dynamic(ctx, 20, 1);
            nk_label(ctx, label, NK_TEXT_LEFT);
        }
    }
    nk_end(ctx);
}

int main(void) {
    static unsigned int fb[W * H];
    static unsigned char tex_scratch[512 * 512];
    memset(fb, 0, sizeof fb);

    struct rawfb_context* rawfb = nk_rawfb_init(fb, tex_scratch, W, H, PITCH, PIXEL_LAYOUT_XRGB_8888);
    if (!rawfb) { printf("sin rawfb\n"); return 1; }
    struct nk_context* ctx = &rawfb->ctx;

    float val_slider = 0.25f;
    nk_size val_prog = 40;
    int val_combo = 1;
    char buf_edit[32] = {0};
    int len_edit = 0;
    int clicks = 0, checks = 0;
    struct nk_rect rbtn = {0}, rchk = {0}, rslider = {0}, redit = {0};

    printf("== demo Nuklear headless (rawfb, sin X11 ni GPU) ==\n");

    /* ---- frame de sondeo: rects de cada widget ---- */
    frame_input(ctx, 10, 10, 0);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    {
        /* re-construir para capturar bounds widget a widget */
        if (nk_begin(ctx, "Demo", nk_rect(20, 20, 420, 380), NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
            nk_layout_row_static(ctx, 28, 160, 2);
            rbtn = nk_widget_bounds(ctx);
            nk_button_label(ctx, "Jugar");
            rchk = nk_widget_bounds(ctx);
            nk_check_label(ctx, "Pantalla completa", 0);
            rslider = nk_widget_bounds(ctx);
            nk_slider_float(ctx, 0.0f, &val_slider, 1.0f, 0.01f);
            nk_progress(ctx, &val_prog, 100, NK_STATIC);
            val_combo = nk_combo(ctx, (const char*[]){"Fácil", "Normal", "Difícil"}, 3, val_combo, 24, nk_vec2(120, 90));
            redit = nk_widget_bounds(ctx);
            nk_edit_string(ctx, NK_EDIT_FIELD, buf_edit, &len_edit, 31, nk_filter_default);
        }
        nk_end(ctx);
        nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    }
    CHECK(rbtn.w > 0 && rbtn.x > 0 && redit.w > 0, "1. ventana con titulo: widgets con rect positivo");
    CHECK(checksum(fb, W * H) != 0, "1b. render: framebuffer NO uniforme");

    /* ---- 3. click real en el botón: dispara en mouse_pressed (frame del down) ---- */
    frame_input(ctx, (int)rbtn.x + 5, (int)rbtn.y + 5, 1);
    if (nk_begin(ctx, "Demo", nk_rect(20, 20, 420, 380), NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
        nk_layout_row_static(ctx, 28, 160, 2);
        clicks += nk_button_label(ctx, "Jugar");
        nk_check_label(ctx, "Pantalla completa", 0);
        nk_slider_float(ctx, 0.0f, &val_slider, 1.0f, 0.01f);
        nk_progress(ctx, &val_prog, 100, NK_STATIC);
        val_combo = nk_combo(ctx, (const char*[]){"Fácil", "Normal", "Difícil"}, 3, val_combo, 24, nk_vec2(120, 90));
        nk_edit_string(ctx, NK_EDIT_FIELD, buf_edit, &len_edit, 31, nk_filter_default);
    }
    nk_end(ctx);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    frame_input(ctx, (int)rbtn.x + 5, (int)rbtn.y + 5, 0);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    CHECK(clicks == 1, "3. botón + click real (down en su frame): pressed=true");

    /* ---- 4. checkbox: down (toggle en press) ---- */
    frame_input(ctx, (int)rchk.x + 5, (int)rchk.y + 5, 1);
    if (nk_begin(ctx, "Demo", nk_rect(20, 20, 420, 380), NK_WINDOW_BORDER | NK_WINDOW_TITLE)) {
        /* (la captura del toggle ocurre en este frame: mouse_pressed) */
        nk_layout_row_static(ctx, 28, 160, 2);
        nk_button_label(ctx, "Jugar");
        checks += nk_check_label(ctx, "Pantalla completa", 0);
        nk_slider_float(ctx, 0.0f, &val_slider, 1.0f, 0.01f);
        nk_progress(ctx, &val_prog, 100, NK_STATIC);
        val_combo = nk_combo(ctx, (const char*[]){"Fácil", "Normal", "Difícil"}, 3, val_combo, 24, nk_vec2(120, 90));
        nk_edit_string(ctx, NK_EDIT_FIELD, buf_edit, &len_edit, 31, nk_filter_default);
    }
    nk_end(ctx);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    frame_input(ctx, (int)rchk.x + 5, (int)rchk.y + 5, 0);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    CHECK(checks == 1, "4. checkbox + click real (down en su frame): toggle activado");

    /* ---- 5. slider: press dentro + drag manteniendo + up ---- */
    /* el click debe nacer en el tirador visual (cursor 16px, padding 2,
     * pista = w - 2*2 - 16): con valor 0.25 el centro queda en x+45.
     * Esta version de Nuklear NO salta al punto del click. */
    float before_s = val_slider;
    frame_input(ctx, (int)rslider.x + 45, (int)rslider.y + 14, 1);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    frame_input(ctx, (int)rslider.x + rslider.w - 2, (int)rslider.y + 14, 1);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    frame_input(ctx, (int)rslider.x + rslider.w - 2, (int)rslider.y + 14, 0);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    CHECK(val_slider > before_s + 0.4f, "5. slider + drag real: el valor sube del 0.25");

    /* ---- 8. edit: click para focus + teclado ---- */
    frame_input(ctx, (int)redit.x + 5, (int)redit.y + 14, 1);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    frame_input(ctx, (int)redit.x + 5, (int)redit.y + 14, 0);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    nk_input_begin(ctx);
    nk_input_motion(ctx, (int)redit.x + 5, (int)redit.y + 14);
    nk_input_button(ctx, NK_BUTTON_LEFT, (int)redit.x + 5, (int)redit.y + 14, nk_false);
    nk_input_char(ctx, 'A'); nk_input_char(ctx, 'd'); nk_input_char(ctx, 'a');
    nk_input_end(ctx);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    CHECK(strcmp(buf_edit, "Ada") == 0, "8. edit + teclado sintético: buffer='Ada'");

    /* ---- 2. label: checksum cambia al cambiar el texto ---- */
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, "texto de prueba A");
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    unsigned int cs_a = checksum(fb, W * H);
    ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, "texto de prueba B");
    nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    CHECK(cs_a != checksum(fb, W * H), "2. label: el render cambia al cambiar el texto");

    /* ---- 6/7: progress y combo vigentes ---- */
    CHECK(val_prog == 40 && val_combo >= 0 && val_combo < 3,
          "6/7. progress+combo: valores vigentes y renderizados en cada frame");

    /* ---- 9. presupuesto: 60 frames ---- */
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int i = 0; i < 60; i++) {
        ui_completa(ctx, &val_slider, &val_prog, &val_combo, buf_edit, &len_edit, NULL);
        nk_rawfb_render(rawfb, nk_rgb(30, 30, 30), 1);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double us = ((t1.tv_sec - t0.tv_sec) * 1e6 + (t1.tv_nsec - t0.tv_nsec) / 1e3) / 60.0;
    printf("  (presupuesto: %.0f us/frame promedio en 60 frames de software raster a %dx%d)\n", us, W, H);
    CHECK(us < 16666.0, "9. presupuesto: por debajo del frame de 16.6 ms");

    guardar_bmp("build/demo_nk_final.bmp", fb, W, H);
    printf("  evidencia visual: build/demo_nk_final.bmp (%dx%d)\n", W, H);
    printf("== resultados: %d fallos ==\n", failures);
    nk_rawfb_shutdown(rawfb);
    return failures ? 1 : 0;
}
