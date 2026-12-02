/* x11.c - the X11 display back end, for Linux and the other Unix
 * systems. Each window has an image of its client area in memory
 * (pixels 0x00RRGGBB) that XPutImage sends to the server. The display
 * must have a TrueColor visual with 24 or 32 bits.
 *
 * The key and mouse events of the window go to the input core. On
 * Linux, the joysticks are /dev/input/js0 to js3.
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

#ifdef __linux__
#include <fcntl.h>
#include <linux/joystick.h>
#include <sys/ioctl.h>
#endif

#include "common.h"

struct sgfx_window {
  Window win;
  GC gc;
  XImage *img;
  uint32_t *buf;
  int width, height;
  int closed;
  sgfx_keyq keys;
  int have_pointer; /* px and py are valid */
  int px, py;       /* the last position of the pointer */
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
  XSelectInput(dpy, w->win,
               ExposureMask | KeyPressMask | KeyReleaseMask | ButtonPressMask |
                   ButtonReleaseMask | PointerMotionMask | FocusChangeMask | StructureNotifyMask);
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

/* Gives the key code (a DIK_ value) of an X11 key event, or 0. The code
 * comes from the key symbol without modifiers, so that the code does not
 * depend on the key codes of the server. */
static int x11_dik(XKeyEvent *e) {
  static const char row1[] = "qwertyuiop", row2[] = "asdfghjkl", row3[] = "zxcvbnm";
  KeySym s = XLookupKeysym(e, 0);
  const char *p;
  if (s >= XK_a && s <= XK_z) {
    if ((p = strchr(row1, (int)s)) != NULL)
      return 0x10 + (int)(p - row1);
    if ((p = strchr(row2, (int)s)) != NULL)
      return 0x1E + (int)(p - row2);
    if ((p = strchr(row3, (int)s)) != NULL)
      return 0x2C + (int)(p - row3);
  }
  if (s >= XK_1 && s <= XK_9)
    return 0x02 + (int)(s - XK_1);
  if (s >= XK_F1 && s <= XK_F10)
    return 0x3B + (int)(s - XK_F1);
  switch (s) {
  case XK_Escape: return 0x01;
  case XK_0: return 0x0B;
  case XK_minus: return 0x0C;
  case XK_equal: return 0x0D;
  case XK_BackSpace: return 0x0E;
  case XK_Tab: case XK_ISO_Left_Tab: return 0x0F;
  case XK_bracketleft: return 0x1A;
  case XK_bracketright: return 0x1B;
  case XK_Return: return 0x1C;
  case XK_Control_L: return 0x1D;
  case XK_semicolon: return 0x27;
  case XK_apostrophe: return 0x28;
  case XK_grave: return 0x29;
  case XK_Shift_L: return 0x2A;
  case XK_backslash: return 0x2B;
  case XK_comma: return 0x33;
  case XK_period: return 0x34;
  case XK_slash: return 0x35;
  case XK_Shift_R: return 0x36;
  case XK_KP_Multiply: return 0x37;
  case XK_Alt_L: case XK_Meta_L: return 0x38;
  case XK_space: return 0x39;
  case XK_Caps_Lock: return 0x3A;
  case XK_Num_Lock: return 0x45;
  case XK_Scroll_Lock: return 0x46;
  case XK_KP_7: case XK_KP_Home: return 0x47;
  case XK_KP_8: case XK_KP_Up: return 0x48;
  case XK_KP_9: case XK_KP_Prior: return 0x49;
  case XK_KP_Subtract: return 0x4A;
  case XK_KP_4: case XK_KP_Left: return 0x4B;
  case XK_KP_5: case XK_KP_Begin: return 0x4C;
  case XK_KP_6: case XK_KP_Right: return 0x4D;
  case XK_KP_Add: return 0x4E;
  case XK_KP_1: case XK_KP_End: return 0x4F;
  case XK_KP_2: case XK_KP_Down: return 0x50;
  case XK_KP_3: case XK_KP_Next: return 0x51;
  case XK_KP_0: case XK_KP_Insert: return 0x52;
  case XK_KP_Decimal: case XK_KP_Delete: return 0x53;
  case XK_less: return 0x56;
  case XK_F11: return 0x57;
  case XK_F12: return 0x58;
  case XK_KP_Enter: return 0x9C;
  case XK_Control_R: return 0x9D;
  case XK_KP_Divide: return 0xB5;
  case XK_Print: return 0xB7;
  case XK_Alt_R: case XK_ISO_Level3_Shift: case XK_Meta_R: return 0xB8;
  case XK_Pause: return 0xC5;
  case XK_Home: return 0xC7;
  case XK_Up: return 0xC8;
  case XK_Prior: return 0xC9;
  case XK_Left: return 0xCB;
  case XK_Right: return 0xCD;
  case XK_End: return 0xCF;
  case XK_Down: return 0xD0;
  case XK_Next: return 0xD1;
  case XK_Insert: return 0xD2;
  case XK_Delete: return 0xD3;
  case XK_Super_L: return 0xDB;
  case XK_Super_R: return 0xDC;
  case XK_Menu: return 0xDD;
  default: return 0;
  }
}

/* Gives 1 when the key release e is a part of an automatic repeat: the
 * next event is a press of the same key at the same time. */
static int x11_is_repeat(XEvent *e) {
  XEvent next;
  if (!XEventsQueued(dpy, QueuedAfterReading))
    return 0;
  XPeekEvent(dpy, &next);
  return next.type == KeyPress && next.xkey.keycode == e->xkey.keycode &&
         next.xkey.time == e->xkey.time;
}

/* Sends a mouse button event to the input core. X11 buttons 4 and 5 are
 * the wheel. */
static void x11_button(XButtonEvent *e, int down) {
  switch (e->button) {
  case Button1:
    sgfx_input_mouse_button(0, down);
    break;
  case Button2:
    sgfx_input_mouse_button(2, down);
    break;
  case Button3:
    sgfx_input_mouse_button(1, down);
    break;
  case Button4:
    if (down)
      sgfx_input_mouse_move(0, 0, 120);
    break;
  case Button5:
    if (down)
      sgfx_input_mouse_move(0, 0, -120);
    break;
  default:
    if (e->button >= 8 && e->button <= 12)
      sgfx_input_mouse_button((int)e->button - 5, down);
    break;
  }
}

/* Sets all the keys and the mouse buttons to up, when the window loses
 * the focus. */
static void x11_release_all(void) {
  const uint8_t *keys = sgfx_input_keys();
  int i;
  for (i = 1; i < 256; i++)
    if (keys[i])
      sgfx_input_key(i, 0);
  for (i = 0; i < 8; i++)
    sgfx_input_mouse_button(i, 0);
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
      sgfx_input_key(x11_dik(&e.xkey), 1);
      break;
    }
    case KeyRelease:
      if (!x11_is_repeat(&e))
        sgfx_input_key(x11_dik(&e.xkey), 0);
      break;
    case ButtonPress:
    case ButtonRelease:
      x11_button(&e.xbutton, e.type == ButtonPress);
      break;
    case MotionNotify:
      if (w->have_pointer)
        sgfx_input_mouse_move(e.xmotion.x - w->px, e.xmotion.y - w->py, 0);
      w->px = e.xmotion.x;
      w->py = e.xmotion.y;
      w->have_pointer = 1;
      break;
    case FocusOut:
      x11_release_all();
      w->have_pointer = 0;
      break;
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

#ifdef __linux__
/* The open joysticks of Linux (file descriptors, -1 when closed), the
 * map of their Linux axes, and the hat axes that are POVs. */
static int joy_fd[SGFX_MAX_JOY] = {-1, -1, -1, -1};
static signed char joy_axis_map[SGFX_MAX_JOY][64]; /* softgfx axis, or -1 */
static signed char joy_hat_map[SGFX_MAX_JOY][64];  /* 2 * POV + (0 x, 1 y), or -1 */
static int joy_hat[SGFX_MAX_JOY][SGFX_JOY_POVS][2];

/* Gives the direction of a hat in hundredths of a degree, or -1. */
static long hat_pov(int x, int y) {
  static const long dir[3][3] = {{31500, 0, 4500}, {27000, -1, 9000}, {22500, 18000, 13500}};
  int cx = x < 0 ? 0 : x > 0 ? 2 : 1, cy = y < 0 ? 0 : y > 0 ? 2 : 1;
  return dir[cy][cx];
}

/* Opens the joysticks /dev/input/js0 to js3. */
static void linux_joy_open(void) {
  int j;
  for (j = 0; j < SGFX_MAX_JOY; j++) {
    char path[32], name[64];
    unsigned char axes = 0, buttons = 0, map[64];
    int fd, a, naxes = 0, npovs = 0;
    snprintf(path, sizeof(path), "/dev/input/js%d", j);
    fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0)
      continue;
    memset(name, 0, sizeof(name));
    memset(map, 0, sizeof(map));
    if (ioctl(fd, JSIOCGNAME(sizeof(name) - 1), name) < 0)
      strcpy(name, "Joystick");
    ioctl(fd, JSIOCGAXES, &axes);
    ioctl(fd, JSIOCGBUTTONS, &buttons);
    if (axes > 64)
      axes = 64;
    /* JSIOCGAXMAP gives the ABS_ code of each axis. ABS_HAT0X (0x10) to
     * ABS_HAT3Y (0x17) are the hats. */
    if (ioctl(fd, JSIOCGAXMAP, map) < 0)
      memset(map, 0, sizeof(map));
    for (a = 0; a < axes; a++) {
      joy_axis_map[j][a] = -1;
      joy_hat_map[j][a] = -1;
      if (map[a] >= 0x10 && map[a] <= 0x17 && (map[a] - 0x10) / 2 < SGFX_JOY_POVS) {
        int p = (map[a] - 0x10) / 2;
        joy_hat_map[j][a] = (signed char)(p * 2 + (map[a] & 1));
        if (p + 1 > npovs)
          npovs = p + 1;
      } else if (naxes < SGFX_JOY_AXES) {
        joy_axis_map[j][a] = (signed char)naxes++;
      }
    }
    joy_fd[j] = fd;
    memset(joy_hat[j], 0, sizeof(joy_hat[j]));
    sgfx_input_joy_attach(j, name, naxes, buttons, npovs);
  }
}

/* Closes the joysticks. */
static void linux_joy_close(void) {
  int j;
  for (j = 0; j < SGFX_MAX_JOY; j++)
    if (joy_fd[j] >= 0) {
      close(joy_fd[j]);
      joy_fd[j] = -1;
    }
}

/* Reads the events of the joysticks. */
static void linux_joy_poll(void) {
  int j;
  for (j = 0; j < SGFX_MAX_JOY; j++) {
    struct js_event ev;
    if (joy_fd[j] < 0)
      continue;
    while (read(joy_fd[j], &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
      int type = ev.type & ~JS_EVENT_INIT;
      if (type == JS_EVENT_BUTTON) {
        sgfx_input_joy_button(j, ev.number, ev.value != 0);
      } else if (type == JS_EVENT_AXIS && ev.number < 64) {
        int a = joy_axis_map[j][ev.number], h = joy_hat_map[j][ev.number];
        if (a >= 0) {
          sgfx_input_joy_axis(j, a, ev.value);
        } else if (h >= 0) {
          joy_hat[j][h / 2][h & 1] = ev.value;
          sgfx_input_joy_pov(j, h / 2, hat_pov(joy_hat[j][h / 2][0], joy_hat[j][h / 2][1]));
        }
      }
    }
  }
}
#endif

/* Starts the input devices: the joysticks of Linux. */
void sgfx_plat_input_open(void) {
#ifdef __linux__
  linux_joy_open();
#endif
}

/* Stops the input devices. */
void sgfx_plat_input_close(void) {
#ifdef __linux__
  linux_joy_close();
#endif
}

/* Reads the events of the window w (the keyboard and the mouse) and the
 * joysticks. */
void sgfx_plat_input_poll(sgfx_hwnd w) {
  if (w && dpy)
    sgfx_plat_pump(w);
#ifdef __linux__
  linux_joy_poll();
#endif
}
