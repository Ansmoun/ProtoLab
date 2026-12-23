/* test_ginput_x11.c — Test de API del adapter X11.
 *
 * No simula eventos X11 (complejo); verifica:
 *   - create con Display/Window válidos
 *   - poll vacío no crashea
 *   - consultas de estado en vacío retornen defaults
 *   - destroy sin leaks (ASan)
 *
 * Requiere DISPLAY válido (Xvfb :99 en sandbox).
 * Compilar y ejecutar desde modules/ginput/:
 *   make -C modules/ginput test_x11
 */
#include <stdio.h>
#include <string.h>
#include <X11/Xlib.h>
#include <X11/keysym.h>
#include "ginput_x11.h"

int main(void)
{
    printf("=== test_ginput_x11 ===\n");

    Display* dpy = XOpenDisplay(NULL);
    if (!dpy) { printf("FALLO: no se pudo abrir DISPLAY\n"); return 1; }
    printf("1. XOpenDisplay OK\n");

    int screen = DefaultScreen(dpy);
    Window win = XCreateSimpleWindow(dpy, RootWindow(dpy, screen),
                                     0, 0, 160, 120, 0, 0, 0);
    XMapWindow(dpy, win);
    XFlush(dpy);
    printf("2. ventana creada\n");

    ginput_x11_t* ctx = ginput_x11_create(dpy, win);
    if (!ctx) { printf("FALLO: ginput_x11_create\n"); return 1; }
    printf("3. ginput_x11_create OK\n");

    /* Poll vacío (sin eventos pendientes) no debe crashear */
    ginput_x11_poll(ctx);
    printf("4. poll vacío OK\n");

    /* Consultas en vacío: defaults */
    if (ginput_x11_key_down(ctx, XK_w))  { printf("FALLO: key_down en vacío\n"); return 1; }
    if (ginput_x11_mouse_button_down(ctx, 1)) { printf("FALLO: button en vacío\n"); return 1; }
    if (ginput_x11_should_quit(ctx))     { printf("FALLO: should_quit en vacío\n"); return 1; }
    int dx = 1, dy = 1;
    ginput_x11_mouse_delta(ctx, &dx, &dy);
    if (dx != 0 || dy != 0) { printf("FALLO: delta en vacío\n"); return 1; }
    printf("5. consultas en vacío OK (defaults correctos)\n");

    /* 5b. Inyección end-to-end: evento KeyPress sintético vía XSendEvent */
    {
        XEvent ev;
        memset(&ev, 0, sizeof(ev));
        ev.xkey.type = KeyPress;
        ev.xkey.window = win;
        ev.xkey.root = RootWindow(dpy, screen);
        ev.xkey.subwindow = None;
        ev.xkey.time = CurrentTime;
        ev.xkey.x = 10; ev.xkey.y = 10;
        ev.xkey.x_root = 10; ev.xkey.y_root = 10;
        ev.xkey.state = 0;
        ev.xkey.keycode = XKeysymToKeycode(dpy, XK_w);
        ev.xkey.same_screen = True;
        if (!XSendEvent(dpy, win, True, KeyPressMask, &ev)) {
            printf("FALLO: XSendEvent KeyPress\n"); return 1;
        }
        XSync(dpy, False);
        ginput_x11_poll(ctx);
        if (!ginput_x11_key_down(ctx, XK_w)) {
            printf("FALLO: KeyPress sintético no detectado\n"); return 1;
        }
        printf("5b. KeyPress sintético (W) detectado OK\n");

        /* KeyRelease sintético */
        ev.xkey.type = KeyRelease;
        XSendEvent(dpy, win, True, KeyReleaseMask, &ev);
        XSync(dpy, False);
        ginput_x11_poll(ctx);
        if (ginput_x11_key_down(ctx, XK_w)) {
            printf("FALLO: KeyRelease sintético no detectado\n"); return 1;
        }
        printf("5c. KeyRelease sintético (W) detectado OK\n");
    }

    ginput_x11_destroy(ctx);
    printf("6. destroy OK\n");

    XDestroyWindow(dpy, win);
    XCloseDisplay(dpy);
    printf("7. cleanup X11 OK\n");

    printf("=== test_ginput_x11: PASS ===\n");
    return 0;
}
