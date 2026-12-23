/* demo_ginput_x11.c — Demo del adapter X11 raw de ginput.
 *
 * Abre una ventana X11, crea el adapter, y en loop:
 *   poll() → print de teclas detectadas → hasta ESC o cierre de ventana.
 *
 * En sandbox: timeout 5s mata el loop (exit 124 esperado) o ESC lo cierra.
 *
 * Compilar (desde repo root):
 *   make -C examples/demo_ginput_x11 demo
 * Ejecutar:
 *   make -C examples/demo_ginput_x11 run
 */
#define _POSIX_C_SOURCE 199309L

#include <stdio.h>
#include <stddef.h>
#include <time.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include "ginput_x11.h"

/* Teclas de interés para el print (WASD + ESPACIO + ESC) */
static const KeySym WATCH[] = {
    XK_w, XK_a, XK_s, XK_d, XK_space, XK_Escape,
    XK_Up, XK_Down, XK_Left, XK_Right
};
static const char* WATCH_NAME[] = {
    "W", "A", "S", "D", "SPACE", "ESC", "UP", "DOWN", "LEFT", "RIGHT"
};
#define NWATCH (sizeof(WATCH)/sizeof(WATCH[0]))

int main(void)
{
    setbuf(stdout, NULL); /* unbuffered: no perder logs si timeout mata */
    printf("=== demo_ginput_x11 ===\n");

    Display* dpy = XOpenDisplay(NULL);
    if (!dpy) { printf("FALLO: no DISPLAY\n"); return 1; }
    printf("1. Display abierto\n");

    int screen = DefaultScreen(dpy);
    Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen),
                                     0, 0, 320, 240, 0, 0, 0x202020);
    XStoreName(dpy, win, "demo_ginput_x11");
    XSelectInput(dpy, win, ExposureMask | StructureNotifyMask);
    XMapWindow(dpy, win);
    XFlush(dpy);
    printf("2. Ventana 320x240 mapeada\n");

    ginput_x11_t* input = ginput_x11_create(dpy, win);
    if (!input) { printf("FALLO: ginput_x11_create\n"); return 1; }
    printf("3. Adapter creado\n");
    printf("   Presiona W/A/S/D/ESPACIO/flechas (print en konsola) o ESC para salir.\n");

    int frames = 0;
    int prev[NWATCH] = {0};
    while (!ginput_x11_should_quit(input) && frames < 100000) {
        ginput_x11_poll(input);

        /* Edge detection: print solo en transición false→true */
        for (size_t i = 0; i < NWATCH; i++) {
            int down = ginput_x11_key_down(input, WATCH[i]);
            if (down && !prev[i]) {
                printf("  [%s] down\n", WATCH_NAME[i]);
                fflush(stdout);
            }
            prev[i] = down;
        }
        if (ginput_x11_key_down(input, XK_Escape)) break;

        int dx = 0, dy = 0;
        ginput_x11_mouse_delta(input, &dx, &dy);
        if (dx || dy) {
            printf("  mouse delta: (%d, %d)\n", dx, dy);
            fflush(stdout);
        }
        if (ginput_x11_mouse_button_down(input, 1))
            printf("  [BTN_IZQ] down\n");

        frames++;
        /* Sleep corto para no busy-loop */
        struct timespec ts = { 0, 16000000 }; /* 16ms ~60fps */
        nanosleep(&ts, NULL);
    }

    printf("loop terminado tras %d frames\n", frames);

    ginput_x11_destroy(input);
    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    printf("demo_ginput_x11: OK\n");
    return 0;
}
