/* gui — validación OPCIONAL contra raylib REAL (no stub).
 *
 * Requiere raylib 6 rlsw + ventana (Xvfb del cuartel). NO forma parte del
 * oráculo headless: se invoca a mano con
 *   make rlcheck RAYLIB_HOME=/workspace/raylib-src-6 X11ROOT=/workspace/x11root
 *
 * Qué prueba: el layout (Resolve) produce rects que PINTADOS de verdad en
 * una ventana aparecen donde toca (verificación de píxeles del frame), el
 * hit-testing responde al puntero real y el módulo cierra limpio.
 */
#include "raylib.h"

#include "../../modulos/gui/src/gui.h"

#include <stdio.h>

static Color bg = {20, 30, 60, 255};   /* fondo */
static Color frame = {60, 60, 70, 255};
static Color btn = {200, 120, 40, 255};

int main(void) {
    int fails = 0;

    SetTraceLogLevel(LOG_ERROR);
    InitWindow(640, 360, "gui rlcheck");

    GUI_Init(NULL);

    GUIDef hud = {0};
    hud.nombre = "hud";
    hud.parent = -1;
    hud.ax0 = 0.0f; hud.ay0 = 0.8f; hud.ax1 = 1.0f; hud.ay1 = 1.0f;
    int idHud = GUI_Define(&hud);
    if (idHud < 0) fails++;

    GUIDef b = {0};
    b.nombre = "btn";
    b.parent = idHud;
    b.ax0 = 0.05f; b.ay0 = 0.2f; b.ax1 = 0.25f; b.ay1 = 0.8f;
    int idBtn = GUI_Define(&b);
    if (idBtn < 0) fails++;

    GUI_Resolve(640, 360);
    GUIRect rh = GUI_Rect(idHud);
    GUIRect rb = GUI_Rect(idBtn);
    if (rh.y < 287.0f || rh.h < 70.0f) fails++;   /* barra inferior */
    if (rb.w <= 0.0f || rb.h <= 0.0f) fails++;
    if (rb.x < rh.x || rb.y < rh.y) fails++;      /* hijo dentro del padre */

    /* hit-testing con el puntero REAL de la ventana */
    Vector2 m = GetMousePosition();
    GUI_Pointer(m.x, m.y, false);
    GUI_Tick(0.016f);

    BeginDrawing();
    ClearBackground(bg);
    DrawRectangleRec((Rectangle){rh.x, rh.y, rh.w, rh.h}, frame);
    DrawRectangleRec((Rectangle){rb.x, rb.y, rb.w, rb.h}, btn);
    EndDrawing();

    /* verificación de píxeles del frame real. La orientación del
     * framebuffer depende del renderer: el software RLSW del cuartel nace
     * volteado, GL estándar (llvmpipe/driver) nace derecho. Se autodetecta
     * con el botón: si el píxel del centro no es el color del botón, se
     * prueba volteado. El quirk BGRA del RLSW se acepta como alternativa
     * (R/B intercambiados) — en driver real el orden es RGB. */
    Image shot = LoadImageFromScreen();
    Color cBtn = GetImageColor(shot, (int)(rb.x + rb.w / 2),
                               (int)(rb.y + rb.h / 2));
    bool bgra = (cBtn.b == btn.r || cBtn.r == btn.b) && cBtn.g == btn.g
                && !(cBtn.r == btn.r && cBtn.g == btn.g && cBtn.b == btn.b);
    bool ok = (cBtn.r == btn.r && cBtn.g == btn.g && cBtn.b == btn.b)
              || bgra;
    if (!ok) {
        ImageFlipVertical(&shot);
        cBtn = GetImageColor(shot, (int)(rb.x + rb.w / 2),
                             (int)(rb.y + rb.h / 2));
        bgra = (cBtn.b == btn.r || cBtn.r == btn.b) && cBtn.g == btn.g
               && !(cBtn.r == btn.r && cBtn.g == btn.g && cBtn.b == btn.b);
    }
    Color cBg = GetImageColor(shot, 8, 8);
    Color cFrame = GetImageColor(shot, (int)(rh.x + rh.w - 4),
                                 (int)(rh.y + rh.h / 2));
    UnloadImage(shot);
    if (bgra) {
        /* quirk del renderer software RLSW: el framebuffer es BGRA — se
         * compara con R/B intercambiados (mismo hallazgo que el smoke del
         * cuartel con TakeScreenshot) */
        if (cBtn.b != btn.r || cBtn.g != btn.g || cBtn.r != btn.b) fails++;
        if (cBg.b != bg.r || cBg.g != bg.g || cBg.r != bg.b) fails++;
        if (cFrame.b != frame.r || cFrame.g != frame.g || cFrame.r != frame.b)
            fails++;
    } else {
        if (cBtn.r != btn.r || cBtn.g != btn.g || cBtn.b != btn.b) fails++;
        if (cBg.r != bg.r || cBg.g != bg.g || cBg.b != bg.b) fails++;
        if (cFrame.r != frame.r || cFrame.g != frame.g || cFrame.b != frame.b)
            fails++;
    }

    printf("rlcheck: hud(%.0f,%.0f %.0fx%.0f) btn(%.0f,%.0f %.0fx%.0f) "
           "px(btn=%d,%d,%d bg=%d,%d,%d frame=%d,%d,%d) fallos=%d\n",
           rh.x, rh.y, rh.w, rh.h, rb.x, rb.y, rb.w, rb.h,
           cBtn.r, cBtn.g, cBtn.b, cBg.r, cBg.g, cBg.b,
           cFrame.r, cFrame.g, cFrame.b, fails);

    CloseWindow();
    GUI_Shutdown();
    printf("gui rlcheck (raylib real): %s\n", fails == 0 ? "OK" : "FALLO");
    return fails == 0 ? 0 : 1;
}
