/* x11.c - the X11 display back end, for Linux and the other Unix
 * systems. Each window has an image of its client area in memory
 * (pixels 0x00RRGGBB) that XPutImage sends to the server. The display
 * must have a TrueColor visual with 24 or 32 bits.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>

#include "common.h"

struct sgfx_window {
  Window win;
  GC gc;
  XImage *img;
  uint32_t *buf;
  int width, height;
  int closed;
  sgfx_keyq keys;
};

static Display *dpy;
static Atom wm_delete;
static int win_count;
static int swap_rb; /* the visual has red in the low bits */

/* Opens the connection to the X server one time. Gives 1 on success. */
static int x11_open(void) {
  Visual *v;
  if (dpy)
    return 1;
  dpy = XOpenDisplay(NULL);
  if (!dpy) {
    fprintf(stderr, "softgfx: cannot open the X display\n");
    return 0;
  }
  v = DefaultVisual(dpy, DefaultScreen(dpy));
  if (DefaultDepth(dpy, DefaultScreen(dpy)) < 24 || v->blue_mask == 0) {
    fprintf(stderr, "softgfx: the X display must have a TrueColor visual with 24 bits\n");
    XCloseDisplay(dpy);
    dpy = NULL;
    return 0;
  }
  swap_rb = v->red_mask == 0xFF;
  wm_delete = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
  return 1;
}

/* Makes the image of the client area of w in a new size. Gives 1 on
 * success. */
static int x11_image(struct sgfx_window *w, int width, int height) {
  uint32_t *buf = (uint32_t *)calloc((size_t)width * (size_t)height, 4);
  XImage *img;
  if (!buf)
    return 0;
  img = XCreateImage(dpy, DefaultVisual(dpy, DefaultScreen(dpy)),
                     (unsigned)DefaultDepth(dpy, DefaultScreen(dpy)), ZPixmap, 0, (char *)buf,
                     (unsigned)width, (unsigned)height, 32, width * 4);
  if (!img) {
    free(buf);
    return 0;
  }
  if (w->img)
    XDestroyImage(w->img); /* frees the old buffer too */
  w->img = img;
  w->buf = buf;
  w->width = width;
  w->height = height;
  return 1;
}

/* Sets the minimum and maximum size of w to its size, so that the user
 * cannot change the size. */
static void x11_fix_size(struct sgfx_window *w) {
  XSizeHints *h = XAllocSizeHints();
  if (!h)
    return;
  h->flags = PMinSize | PMaxSize;
  h->min_width = h->max_width = w->width;
  h->min_height = h->max_height = w->height;
  XSetWMNormalHints(dpy, w->win, h);
  XFree(h);
}

/* Makes and shows an X11 window of width x height pixels. */
sgfx_hwnd sgfx_plat_create_window(const char *title, int width, int height) {
  struct sgfx_window *w;
  int scr;
  if (!x11_open())
    return NULL;
  w = (struct sgfx_window *)calloc(1, sizeof(*w));
  if (!w)
    return NULL;
  scr = DefaultScreen(dpy);
  w->win = XCreateSimpleWindow(dpy, RootWindow(dpy, scr), 0, 0, (unsigned)width,
                               (unsigned)height, 0, BlackPixel(dpy, scr), BlackPixel(dpy, scr));
  if (!x11_image(w, width, height)) {
    XDestroyWindow(dpy, w->win);
    free(w);
    return NULL;
  }
  XStoreName(dpy, w->win, title ? title : "softgfx");
  XSelectInput(dpy, w->win, ExposureMask | KeyPressMask | StructureNotifyMask);
  XSetWMProtocols(dpy, w->win, &wm_delete, 1);
  x11_fix_size(w);
  w->gc = XCreateGC(dpy, w->win, 0, NULL);
  XMapWindow(dpy, w->win);
  XFlush(dpy);
  win_count++;
  return w;
}

/* Destroys an X11 window. Closes the display after the last window. */
void sgfx_plat_destroy_window(sgfx_hwnd w) {
  if (!w)
    return;
  XFreeGC(dpy, w->gc);
  XDestroyImage(w->img);
  XDestroyWindow(dpy, w->win);
  free(w);
  if (--win_count == 0) {
    XCloseDisplay(dpy);
    dpy = NULL;
  }
}

/* Changes an X11 key event to a softgfx key. Gives 0 for other keys. */
static int x11_key(XKeyEvent *e) {
  char ch[8];
  KeySym sym;
  int n = XLookupString(e, ch, sizeof(ch), &sym, NULL);
  switch (sym) {
  case XK_Left:
    return SGFX_KEY_LEFT;
  case XK_Right:
    return SGFX_KEY_RIGHT;
  case XK_Up:
    return SGFX_KEY_UP;
  case XK_Down:
    return SGFX_KEY_DOWN;
  default:
    return n > 0 ? (unsigned char)ch[0] : 0;
  }
}

/* Processes the X11 events of all windows. Gives 0 when w is closed. */
int sgfx_plat_pump(sgfx_hwnd w) {
  while (XPending(dpy)) {
    XEvent e;
    XNextEvent(dpy, &e);
    if (e.xany.window != w->win)
      continue;
    switch (e.type) {
    case Expose:
      if (e.xexpose.count == 0)
        XPutImage(dpy, w->win, w->gc, w->img, 0, 0, 0, 0, (unsigned)w->width,
                  (unsigned)w->height);
      break;
    case KeyPress: {
      int k = x11_key(&e.xkey);
      if (k)
        sgfx_keyq_push(&w->keys, k);
      break;
    }
    case ClientMessage:
      if ((Atom)e.xclient.data.l[0] == wm_delete)
        w->closed = 1;
      break;
    default:
      break;
    }
  }
  return !w->closed;
}

/* Gives the next key, or 0. */
int sgfx_plat_read_key(sgfx_hwnd w) {
  return sgfx_keyq_pop(&w->keys);
}

/* Gives the size of the client area. */
void sgfx_plat_client_size(sgfx_hwnd w, int *width, int *height) {
  *width = w->width;
  *height = w->height;
}

/* Scales the rectangle sr of src into the rectangle dr of the window
 * and sends that part to the server. */
int sgfx_plat_present(sgfx_hwnd w, const sgfx_bits *src, const sgfx_irect *sr,
                      const sgfx_irect *dr) {
  sgfx_irect d = *dr;
  if (d.w <= 0 || d.h <= 0)
    return 1;
  if (d.x < 0 || d.y < 0 || d.x + d.w > w->width || d.y + d.h > w->height) {
    /* Show only the part in the window: scale to a temporary image. */
    uint32_t *tmp = (uint32_t *)malloc((size_t)d.w * (size_t)d.h * 4);
    int y, x0, x1, y0, y1;
    if (!tmp)
      return 0;
    sgfx_scale_to_rgb(tmp, d.w, d.w, d.h, src, sr);
    x0 = d.x < 0 ? -d.x : 0;
    y0 = d.y < 0 ? -d.y : 0;
    x1 = d.x + d.w > w->width ? w->width - d.x : d.w;
    y1 = d.y + d.h > w->height ? w->height - d.y : d.h;
    if (x1 <= x0 || y1 <= y0) {
      free(tmp);
      return 1;
    }
    for (y = y0; y < y1; y++)
      memcpy(w->buf + (long)(d.y + y) * w->width + d.x + x0, tmp + (long)y * d.w + x0,
             (size_t)(x1 - x0) * 4);
    free(tmp);
    d.x += x0;
    d.y += y0;
    d.w = x1 - x0;
    d.h = y1 - y0;
  } else {
    sgfx_scale_to_rgb(w->buf + (long)d.y * w->width + d.x, w->width, d.w, d.h, src, sr);
  }
  if (swap_rb) {
    int x, y;
    for (y = d.y; y < d.y + d.h; y++)
      for (x = d.x; x < d.x + d.w; x++) {
        uint32_t v = w->buf[(long)y * w->width + x];
        w->buf[(long)y * w->width + x] = ((v & 0xFF) << 16) | (v & 0xFF00) | ((v >> 16) & 0xFF);
      }
  }
  XPutImage(dpy, w->win, w->gc, w->img, d.x, d.y, d.x, d.y, (unsigned)d.w, (unsigned)d.h);
  XFlush(dpy);
  return 1;
}

/* Changes the client area of the window to the size of the mode. */
int sgfx_plat_set_mode(sgfx_hwnd w, int width, int height, int bpp) {
  (void)bpp;
  if (width == w->width && height == w->height)
    return 1;
  if (!x11_image(w, width, height))
    return 0;
  x11_fix_size(w);
  XResizeWindow(dpy, w->win, (unsigned)width, (unsigned)height);
  XFlush(dpy);
  return 1;
}

/* Does nothing: the window keeps the size of the last mode. */
void sgfx_plat_restore_mode(sgfx_hwnd w) {
  (void)w;
}

/* Gives the window display modes. */
void sgfx_plat_enum_modes(int (*cb)(void *ctx, int width, int height, int bpp), void *ctx) {
  sgfx_enum_window_modes(cb, ctx, 32);
}

/* Gives the size of the screen with 32 bits. */
void sgfx_plat_display_mode(int *width, int *height, int *bpp) {
  *width = 640;
  *height = 480;
  *bpp = 32;
  if (x11_open()) {
    *width = DisplayWidth(dpy, DefaultScreen(dpy));
    *height = DisplayHeight(dpy, DefaultScreen(dpy));
  }
}

/* Waits to the next 1/60 second. X11 does not tell the vertical blank. */
void sgfx_plat_wait_vblank(void) {
  unsigned long t = sgfx_plat_ticks();
  unsigned long next = (t / 17 + 1) * 17;
  usleep((useconds_t)((next - t) * 1000));
}

/* Gives the time of day in milliseconds. */
unsigned long sgfx_plat_ticks(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (unsigned long)tv.tv_sec * 1000UL + (unsigned long)tv.tv_usec / 1000UL;
}

/* Gives "x11". */
const char *sgfx_plat_name(void) {
  return "x11";
}

/* The X11 back end does not keep the frame for the tests. Gives 0. */
int sgfx_plat_frame(sgfx_hwnd w, const uint32_t **pixels, int *width, int *height) {
  (void)w;
  (void)pixels;
  (void)width;
  (void)height;
  return 0;
}
