/* ginput_x11.h — Adapter X11 raw para el módulo ginput (ProtoLab).
 *
 * Adapter de BAJO NIVEL: mantiene el estado crudo de teclas y ratón
 * leyendo eventos X11. NO integra con el sistema de acciones de ginput
 * (GI_*); el caller puede alimentar el núcleo con GI_SetButton/GI_SetAxis
 * si lo desea, o usar este adapter directamente.
 *
 * Comparte Display* con grender3d: el caller (p.ej. FPS) crea la ventana
 * vía grender3d y pasa el mismo Display* a ambos módulos.
 *
 * Eventos manejados: KeyPress, KeyRelease, MotionNotify,
 * ButtonPress, ButtonRelease, ClientMessage (WM_DELETE), ConfigureNotify.
 *
 * C99 puro. Depende de X11 (libX11).
 *
 * API:
 *   ginput_x11_t* ginput_x11_create(Display* dpy, Window win);
 *   void          ginput_x11_poll(ginput_x11_t* ctx);  // 1 call/frame
 *   int           ginput_x11_key_down(const ginput_x11_t* ctx, KeySym ks);
 *   int           ginput_x11_mouse_button_down(const ginput_x11_t* ctx, int button);
 *   void          ginput_x11_mouse_delta(ginput_x11_t* ctx, int* dx, int* dy);
 *   int           ginput_x11_should_quit(const ginput_x11_t* ctx);
 *   void          ginput_x11_grab_pointer(ginput_x11_t* ctx);
 *   void          ginput_x11_ungrab_pointer(ginput_x11_t* ctx);
 *   void          ginput_x11_poll_warp(ginput_x11_t* ctx);
 *   void          ginput_x11_destroy(ginput_x11_t* ctx);
 */
#ifndef GINPUT_X11_H
#define GINPUT_X11_H

#include <X11/Xlib.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ginput_x11_s ginput_x11_t;

/* Crea el adapter sobre una ventana X11 existente (no crea ventana).
 * dpy y win deben ser válidos y la ventana debe estar mapeada.
 * Retorna NULL si falla. */
ginput_x11_t* ginput_x11_create(Display* dpy, Window win);

/* Lee todos los eventos X11 pendientes (no bloqueante).
 * Una llamada por frame, antes de consultar el estado. */
void ginput_x11_poll(ginput_x11_t* ctx);

/* 1 si la tecla (keysym X11, p.ej. XK_w, XK_Escape) está presionada. */
int ginput_x11_key_down(const ginput_x11_t* ctx, KeySym ks);

/* 1 si el botón de ratón (1=izq, 2=medio, 3=der) está presionado. */
int ginput_x11_mouse_button_down(const ginput_x11_t* ctx, int button);

/* Delta de ratón acumulado desde el último poll/lectura.
 * Resetea los acumuladores al leer. dx/dy pueden ser NULL. */
void ginput_x11_mouse_delta(ginput_x11_t* ctx, int* dx, int* dy);

/* 1 si se recibió WM_DELETE_WINDOW (el usuario cerró la ventana). */
int ginput_x11_should_quit(const ginput_x11_t* ctx);

/* Captura el puntero (XGrabPointer) para mouse-look infinito.
 * Requiere la ventana mapeada y con foco: llamar DESPUÉS de
 * XMapWindow + XFlush + XSync. Si el grab falla, no hace nada
 * (el adapter sigue funcionando sin captura). */
void ginput_x11_grab_pointer(ginput_x11_t* ctx);

/* Libera la captura del puntero (XUngrabPointer). */
void ginput_x11_ungrab_pointer(ginput_x11_t* ctx);

/* Equivalente a poll(), pero si el puntero está capturado,
 * re-centra el cursor en cada frame (XWarpPointer al centro)
 * para permitir movimiento infinito sin llegar al borde.
 * El delta del warp en sí se ignora (no contamina el accum). */
void ginput_x11_poll_warp(ginput_x11_t* ctx);

void ginput_x11_destroy(ginput_x11_t* ctx);

#ifdef __cplusplus
}
#endif

#endif /* GINPUT_X11_H */
