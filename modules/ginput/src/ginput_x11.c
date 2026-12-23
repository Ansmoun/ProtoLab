/* ginput_x11.c — Implementación del adapter X11 raw para ginput.
 *
 * Mantiene estado crudo de teclas (lista de keysyms presionados) y ratón
 * (botones + delta acumulado). Lee eventos X11 de forma no bloqueante.
 */
#include "ginput_x11.h"

#include <stdlib.h>
#include <string.h>

struct ginput_x11_s {
    Display* dpy;
    Window   win;

    /* Teclas presionadas: lista dinámica de KeySym */
    KeySym*  pressed;
    int      num_pressed;
    int      cap_pressed;

    /* Botones de ratón: bitmask (bit N-1 = botón N) */
    unsigned int mouse_buttons;

    /* Delta de ratón acumulado (reset al leer) */
    int mouse_dx;
    int mouse_dy;
    int last_x;
    int last_y;
    int has_last_pos;
    int warp_mode;

    /* Flag de cierre (WM_DELETE_WINDOW) */
    int should_quit;

    /* Atom WM_DELETE_WINDOW cacheado */
    Atom wm_delete;

    /* Pointer grab (mouse-look infinito) */
    int grabbed;
    int win_width;
    int win_height;
};

ginput_x11_t* ginput_x11_create(Display* dpy, Window win)
{
    if (!dpy || !win) return NULL;

    ginput_x11_t* ctx = (ginput_x11_t*)calloc(1, sizeof(*ctx));
    if (!ctx) return NULL;

    ctx->dpy = dpy;
    ctx->win = win;
    ctx->wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);

    /* Suscribirse a eventos de teclado y ratón en la ventana */
    XSelectInput(dpy, win,
                 KeyPressMask | KeyReleaseMask |
                 ButtonPressMask | ButtonReleaseMask |
                 PointerMotionMask |
                 StructureNotifyMask);

    return ctx;
}

static int key_index(const ginput_x11_t* ctx, KeySym ks)
{
    for (int i = 0; i < ctx->num_pressed; i++)
        if (ctx->pressed[i] == ks) return i;
    return -1;
}

static void key_add(ginput_x11_t* ctx, KeySym ks)
{
    if (key_index(ctx, ks) >= 0) return; /* ya está */
    if (ctx->num_pressed >= ctx->cap_pressed) {
        int newcap = ctx->cap_pressed ? ctx->cap_pressed * 2 : 16;
        KeySym* np = (KeySym*)realloc(ctx->pressed, (size_t)newcap * sizeof(KeySym));
        if (!np) return;
        ctx->pressed = np;
        ctx->cap_pressed = newcap;
    }
    ctx->pressed[ctx->num_pressed++] = ks;
}

static void key_remove(ginput_x11_t* ctx, KeySym ks)
{
    int i = key_index(ctx, ks);
    if (i < 0) return;
    memmove(&ctx->pressed[i], &ctx->pressed[i + 1],
            (size_t)(ctx->num_pressed - i - 1) * sizeof(KeySym));
    ctx->num_pressed--;
}

void ginput_x11_poll(ginput_x11_t* ctx)
{
    if (!ctx || !ctx->dpy) return;

    while (XPending(ctx->dpy)) {
        XEvent ev;
        XNextEvent(ctx->dpy, &ev);

        switch (ev.type) {
        case KeyPress: {
            KeySym ks = XLookupKeysym(&ev.xkey, 0);
            key_add(ctx, ks);
            break;
        }
        case KeyRelease: {
            KeySym ks = XLookupKeysym(&ev.xkey, 0);
            key_remove(ctx, ks);
            break;
        }
        case MotionNotify: {
            if (ctx->warp_mode) break;
            int x = ev.xmotion.x;
            int y = ev.xmotion.y;
            if (ctx->has_last_pos) {
                ctx->mouse_dx += x - ctx->last_x;
                ctx->mouse_dy += y - ctx->last_y;
            }
            ctx->last_x = x;
            ctx->last_y = y;
            ctx->has_last_pos = 1;
            break;
        }
        case ButtonPress:
            ctx->mouse_buttons |=  (1u << (ev.xbutton.button - 1));
            break;
        case ButtonRelease:
            ctx->mouse_buttons &= ~(1u << (ev.xbutton.button - 1));
            break;
        case ClientMessage:
            if ((Atom)ev.xclient.data.l[0] == ctx->wm_delete)
                ctx->should_quit = 1;
            break;
        case ConfigureNotify:
            /* El caller puede consultar el nuevo tamaño si lo necesita.
             * Por simplicidad no se almacena; grender3d maneja su propio
             * redimensionado si aplica. */
            break;
        default:
            break;
        }
    }
}

int ginput_x11_key_down(const ginput_x11_t* ctx, KeySym ks)
{
    if (!ctx) return 0;
    return key_index(ctx, ks) >= 0;
}

int ginput_x11_mouse_button_down(const ginput_x11_t* ctx, int button)
{
    if (!ctx || button < 1 || button > 8) return 0;
    return (ctx->mouse_buttons & (1u << (button - 1))) != 0;
}

void ginput_x11_mouse_delta(ginput_x11_t* ctx, int* dx, int* dy)
{
    if (!ctx) return;
    if (dx) { *dx = ctx->mouse_dx; ctx->mouse_dx = 0; }
    if (dy) { *dy = ctx->mouse_dy; ctx->mouse_dy = 0; }
}

int ginput_x11_should_quit(const ginput_x11_t* ctx)
{
    return ctx ? ctx->should_quit : 1;
}

void ginput_x11_grab_pointer(ginput_x11_t* ctx)
{
    if (!ctx || !ctx->dpy || ctx->grabbed) return;

    XWindowAttributes attr;
    if (XGetWindowAttributes(ctx->dpy, ctx->win, &attr) == 0) return;
    ctx->win_width  = attr.width;
    ctx->win_height = attr.height;

    int rc = XGrabPointer(ctx->dpy, ctx->win, True,
                          PointerMotionMask | ButtonPressMask | ButtonReleaseMask,
                          GrabModeAsync, GrabModeAsync,
                          None, None, CurrentTime);
    if (rc == GrabSuccess) {
        ctx->grabbed = 1;
        ctx->has_last_pos = 0;
        ctx->mouse_dx = 0;
        ctx->mouse_dy = 0;
    }
    XFlush(ctx->dpy);
}

void ginput_x11_ungrab_pointer(ginput_x11_t* ctx)
{
    if (!ctx || !ctx->dpy || !ctx->grabbed) return;
    XUngrabPointer(ctx->dpy, CurrentTime);
    XFlush(ctx->dpy);
    ctx->grabbed = 0;
    ctx->has_last_pos = 0;
}

void ginput_x11_poll_warp(ginput_x11_t* ctx)
{
    if (!ctx) return;
    if (!ctx->grabbed) {
        ginput_x11_poll(ctx);
        return;
    }

    ctx->warp_mode = 1;
    ginput_x11_poll(ctx);
    ctx->warp_mode = 0;

    int cx = ctx->win_width / 2;
    int cy = ctx->win_height / 2;
    int x = cx, y = cy;
    int root_x = 0, root_y = 0;
    unsigned int mask = 0;
    Window root = None, child = None;
    if (XQueryPointer(ctx->dpy, ctx->win, &root, &child,
                      &root_x, &root_y, &x, &y, &mask) && ctx->has_last_pos) {
        ctx->mouse_dx += x - ctx->last_x;
        ctx->mouse_dy += y - ctx->last_y;
    }

    XWarpPointer(ctx->dpy, None, ctx->win, 0, 0, 0, 0, cx, cy);
    ctx->last_x = cx;
    ctx->last_y = cy;
    ctx->has_last_pos = 1;
    XFlush(ctx->dpy);
}

void ginput_x11_destroy(ginput_x11_t* ctx)
{
    if (!ctx) return;
    if (ctx->grabbed) ginput_x11_ungrab_pointer(ctx);
    free(ctx->pressed);
    free(ctx);
}
