/* carbon.c - the display back end of Mac OS X 10.3 to 10.7 (PowerPC and
 * 32-bit Intel). A window is a Carbon window. Each window has an image
 * of its client area (a GWorld on a buffer of 32-bit ARGB pixels) that
 * CopyBits sends to the window.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <Carbon/Carbon.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

#include "common.h"

/* The values of k32ARGBPixelFormat and eventNotHandledErr. Some SDK
 * headers do not declare them. */
#define SGFX_PIXEL_FORMAT_ARGB32 0x00000020
#define SGFX_EVENT_NOT_HANDLED (-9874)

struct sgfx_window {
  WindowRef win;
  GWorldPtr gw;
  uint32_t *buf;
  int width, height;
  int closed;
  sgfx_keyq keys;
};

/* Makes the image of the client area of w in a new size. Gives 1 on
 * success. */
static int mac_image(struct sgfx_window *w, int width, int height) {
  Rect r;
  GWorldPtr gw = NULL;
  uint32_t *buf = (uint32_t *)calloc((size_t)width * (size_t)height, 4);
  if (!buf)
    return 0;
  SetRect(&r, 0, 0, (short)width, (short)height);
  if (NewGWorldFromPtr(&gw, SGFX_PIXEL_FORMAT_ARGB32, &r, NULL, NULL, 0, (Ptr)buf, (long)width * 4) !=
      noErr) {
    free(buf);
    return 0;
  }
  if (w->gw)
    DisposeGWorld(w->gw);
  free(w->buf);
  w->gw = gw;
  w->buf = buf;
  w->width = width;
  w->height = height;
  return 1;
}

/* Copies the rectangle (x, y, width, height) of the image to the
 * window. */
static void mac_show(struct sgfx_window *w, int x, int y, int width, int height) {
  Rect r;
  CGrafPtr port = GetWindowPort(w->win);
  GrafPtr old;
  SetRect(&r, (short)x, (short)y, (short)(x + width), (short)(y + height));
  GetPort(&old);
  SetPort((GrafPtr)port);
  ForeColor(blackColor);
  BackColor(whiteColor);
  CopyBits(GetPortBitMapForCopyBits(w->gw), GetPortBitMapForCopyBits(port), &r, &r, srcCopy,
           NULL);
  QDFlushPortBuffer(port, NULL);
  SetPort(old);
}

/* Handles the events of a window: close, draw and keys. */
static pascal OSStatus mac_handler(EventHandlerCallRef next, EventRef ev, void *data) {
  struct sgfx_window *w = (struct sgfx_window *)data;
  UInt32 cls = GetEventClass(ev), kind = GetEventKind(ev);
  (void)next;
  if (cls == kEventClassWindow && kind == kEventWindowClose) {
    w->closed = 1;
    return noErr;
  }
  if (cls == kEventClassWindow && kind == kEventWindowDrawContent) {
    mac_show(w, 0, 0, w->width, w->height);
    return noErr;
  }
  if (cls == kEventClassKeyboard && (kind == kEventRawKeyDown || kind == kEventRawKeyRepeat)) {
    UInt32 code = 0;
    char ch = 0;
    int k;
    GetEventParameter(ev, kEventParamKeyCode, typeUInt32, NULL, sizeof(code), NULL, &code);
    GetEventParameter(ev, kEventParamKeyMacCharCodes, typeChar, NULL, sizeof(ch), NULL, &ch);
    switch (code) {
    case 123:
      k = SGFX_KEY_LEFT;
      break;
    case 124:
      k = SGFX_KEY_RIGHT;
      break;
    case 125:
      k = SGFX_KEY_DOWN;
      break;
    case 126:
      k = SGFX_KEY_UP;
      break;
    default:
      k = (unsigned char)ch;
      break;
    }
    if (k)
      sgfx_keyq_push(&w->keys, k);
    return noErr;
  }
  return SGFX_EVENT_NOT_HANDLED;
}

/* Makes and shows a Carbon window of width x height pixels. */
sgfx_hwnd sgfx_plat_create_window(const char *title, int width, int height) {
  static const EventTypeSpec events[] = {
      {kEventClassWindow, kEventWindowClose},
      {kEventClassWindow, kEventWindowDrawContent},
      {kEventClassKeyboard, kEventRawKeyDown},
      {kEventClassKeyboard, kEventRawKeyRepeat},
  };
  ProcessSerialNumber psn = {0, kCurrentProcess};
  struct sgfx_window *w;
  CFStringRef cf;
  Rect r;
  w = (struct sgfx_window *)calloc(1, sizeof(*w));
  if (!w)
    return NULL;
  /* A program without a bundle must ask to be a program in the front. */
  TransformProcessType(&psn, kProcessTransformToForegroundApplication);
  SetFrontProcess(&psn);
  SetRect(&r, 40, 60, (short)(40 + width), (short)(60 + height));
  if (CreateNewWindow(kDocumentWindowClass,
                      kWindowCloseBoxAttribute | kWindowCollapseBoxAttribute |
                          kWindowStandardHandlerAttribute,
                      &r, &w->win) != noErr) {
    free(w);
    return NULL;
  }
  if (!mac_image(w, width, height)) {
    DisposeWindow(w->win);
    free(w);
    return NULL;
  }
  cf = CFStringCreateWithCString(NULL, title ? title : "softgfx", kCFStringEncodingMacRoman);
  if (cf) {
    SetWindowTitleWithCFString(w->win, cf);
    CFRelease(cf);
  }
  InstallWindowEventHandler(w->win, NewEventHandlerUPP(mac_handler),
                            sizeof(events) / sizeof(events[0]), events, w, NULL);
  RepositionWindow(w->win, NULL, kWindowCascadeOnMainScreen);
  ShowWindow(w->win);
  SelectWindow(w->win);
  return w;
}

/* Destroys a Carbon window. */
void sgfx_plat_destroy_window(sgfx_hwnd w) {
  if (!w)
    return;
  DisposeWindow(w->win);
  DisposeGWorld(w->gw);
  free(w->buf);
  free(w);
}

/* Sends the waiting events to their handlers. Gives 0 when w is
 * closed. */
int sgfx_plat_pump(sgfx_hwnd w) {
  EventRef ev;
  EventTargetRef target = GetEventDispatcherTarget();
  while (ReceiveNextEvent(0, NULL, kEventDurationNoWait, true, &ev) == noErr) {
    SendEventToEventTarget(ev, target);
    ReleaseEvent(ev);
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

/* Scales the rectangle sr of src into the rectangle dr of the image and
 * copies that part to the window. */
int sgfx_plat_present(sgfx_hwnd w, const sgfx_bits *src, const sgfx_irect *sr,
                      const sgfx_irect *dr) {
  sgfx_irect d = *dr;
  int x0 = 0, y0 = 0, y;
  uint32_t *tmp;
  if (d.x < 0) {
    x0 = -d.x;
  }
  if (d.y < 0) {
    y0 = -d.y;
  }
  tmp = (uint32_t *)malloc((size_t)d.w * (size_t)d.h * 4);
  if (!tmp)
    return 0;
  sgfx_scale_to_rgb(tmp, d.w, d.w, d.h, src, sr);
  d.x += x0;
  d.y += y0;
  d.w -= x0;
  d.h -= y0;
  if (d.x + d.w > w->width)
    d.w = w->width - d.x;
  if (d.y + d.h > w->height)
    d.h = w->height - d.y;
  if (d.w <= 0 || d.h <= 0) {
    free(tmp);
    return 1;
  }
  for (y = 0; y < d.h; y++) {
    const uint32_t *s = tmp + (long)(y + y0) * dr->w + x0;
    uint32_t *o = w->buf + (long)(d.y + y) * w->width + d.x;
#ifdef __LITTLE_ENDIAN__
    int x;
    /* The GWorld has the bytes A, R, G, B in memory. */
    for (x = 0; x < d.w; x++) {
      uint32_t v = s[x];
      o[x] = ((v & 0xFF) << 24) | ((v & 0xFF00) << 8) | ((v >> 8) & 0xFF00);
    }
#else
    memcpy(o, s, (size_t)d.w * 4);
#endif
  }
  free(tmp);
  mac_show(w, d.x, d.y, d.w, d.h);
  return 1;
}

/* Changes the size of the client area to the size of the mode. */
int sgfx_plat_set_mode(sgfx_hwnd w, int width, int height, int bpp) {
  (void)bpp;
  if (width == w->width && height == w->height)
    return 1;
  if (!mac_image(w, width, height))
    return 0;
  SizeWindow(w->win, (short)width, (short)height, true);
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

/* Gives the size of the main display with 32 bits. */
void sgfx_plat_display_mode(int *width, int *height, int *bpp) {
  CGDirectDisplayID d = CGMainDisplayID();
  *width = (int)CGDisplayPixelsWide(d);
  *height = (int)CGDisplayPixelsHigh(d);
  *bpp = 32;
}

/* Waits to the next 1/60 second. */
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

/* Gives "carbon". */
const char *sgfx_plat_name(void) {
  return "carbon";
}

/* The Carbon back end does not keep the frame for the tests. Gives 0. */
int sgfx_plat_frame(sgfx_hwnd w, const uint32_t **pixels, int *width, int *height) {
  (void)w;
  (void)pixels;
  (void)width;
  (void)height;
  return 0;
}
