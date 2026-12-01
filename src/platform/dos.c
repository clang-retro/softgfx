/* dos.c - the display back end of 32-bit DOS (i386-pc-msdos). The
 * window is the full screen. It uses VGA mode 13h for 320 x 200 with
 * 8 bits, and VESA modes with a linear frame buffer for the other
 * sizes. The keyboard is read through INT 16h.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <dos.h>
#include <dpmi.h>
#include <i86.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

/* A video mode: its number, size and format. */
typedef struct dos_mode {
  int number; /* 0x13, or a VESA mode number */
  int width, height, bpp;
  long pitch;
  uint32_t phys;
  sgfx_format fmt;
} dos_mode;

struct sgfx_window {
  int open;
  sgfx_keyq keys;
};

static struct sgfx_window screen;
static dos_mode modes[64];
static int mode_count = -1;
static dos_mode cur;           /* the current mode */
static uint8_t *fb;            /* the frame buffer of the current mode */
static __dpmi_meminfo fb_map;  /* the mapping of the linear frame buffer */
static sgfx_rgb dac[256];      /* the palette in the DAC */
static int dac_valid;
static sgfx_rgb halftone[256]; /* for 16 and 32-bit sources in 8-bit modes */

/* Sets a BIOS video mode with INT 10h. */
static void bios_mode(int mode) {
  union REGS r;
  memset(&r, 0, sizeof(r));
  r.w.ax = (unsigned short)mode;
  int386(0x10, &r, &r);
}

/* Makes the format of a VESA mode from its mode information block. */
static void vesa_format(dos_mode *m, const uint8_t *info) {
  int bpp = info[25];
  if (bpp == 8) {
    sgfx_format_default(&m->fmt, 8);
    m->bpp = 8;
    return;
  }
  m->fmt.bpp = bpp == 15 ? 16 : bpp;
  m->fmt.rmask = (uint32_t)((1UL << info[31]) - 1) << info[32];
  m->fmt.gmask = (uint32_t)((1UL << info[33]) - 1) << info[34];
  m->fmt.bmask = (uint32_t)((1UL << info[35]) - 1) << info[36];
  m->bpp = m->fmt.bpp;
}

/* Reads the list of video modes one time: mode 13h and the VESA modes
 * with a linear frame buffer and 8, 15, 16, 24 or 32 bits. */
static void load_modes(void) {
  int sel, seg, n = 0, i;
  uint8_t *buf;
  uint16_t list[128];
  __dpmi_regs rm;
  if (mode_count >= 0)
    return;
  modes[0].number = 0x13;
  modes[0].width = 320;
  modes[0].height = 200;
  modes[0].bpp = 8;
  modes[0].pitch = 320;
  modes[0].phys = 0xA0000;
  sgfx_format_default(&modes[0].fmt, 8);
  mode_count = 1;
  seg = __dpmi_allocate_dos_memory(64, &sel); /* 1 KiB */
  if (seg <= 0)
    return;
  buf = (uint8_t *)((uintptr_t)seg * 16);
  memset(buf, 0, 512);
  memcpy(buf, "VBE2", 4);
  memset(&rm, 0, sizeof(rm));
  rm.x.ax = 0x4F00;
  rm.x.es = (unsigned short)seg;
  rm.x.di = 0;
  __dpmi_int(0x10, &rm);
  if (rm.x.ax == 0x004F && memcmp(buf, "VESA", 4) == 0) {
    uint32_t fp = *(uint32_t *)(buf + 14);
    const uint16_t *src = (const uint16_t *)(uintptr_t)(((fp >> 16) << 4) + (fp & 0xFFFF));
    /* Copy the list first: it can be in the buffer itself. */
    while (n < 127 && src[n] != 0xFFFF) {
      list[n] = src[n];
      n++;
    }
  }
  for (i = 0; i < n && mode_count < 64; i++) {
    dos_mode *m = &modes[mode_count];
    int bpp;
    memset(buf, 0, 256);
    memset(&rm, 0, sizeof(rm));
    rm.x.ax = 0x4F01;
    rm.x.cx = list[i];
    rm.x.es = (unsigned short)seg;
    rm.x.di = 0;
    __dpmi_int(0x10, &rm);
    if (rm.x.ax != 0x004F)
      continue;
    /* Supported (bit 0), graphics (bit 4) and a linear frame buffer (bit 7). */
    if ((buf[0] & 0x91) != 0x91)
      continue;
    bpp = buf[25];
    if (bpp != 8 && bpp != 15 && bpp != 16 && bpp != 24 && bpp != 32)
      continue;
    if (bpp == 8 ? buf[27] != 4 : buf[27] != 6)
      continue;
    m->number = list[i];
    m->width = *(uint16_t *)(buf + 18);
    m->height = *(uint16_t *)(buf + 20);
    m->pitch = *(uint16_t *)(buf + 16);
    m->phys = *(uint32_t *)(buf + 40);
    if (!m->phys)
      continue;
    vesa_format(m, buf);
    mode_count++;
  }
  __dpmi_free_dos_memory(sel);
}

/* Sets the video mode m and maps its frame buffer. Gives 1 on success. */
static int dos_set(const dos_mode *m) {
  if (fb_map.size) {
    __dpmi_free_physical_address_mapping(&fb_map);
    fb_map.size = 0;
  }
  if (m->number == 0x13) {
    bios_mode(0x13);
    fb = (uint8_t *)0xA0000;
  } else {
    __dpmi_regs rm;
    fb_map.address = m->phys;
    fb_map.size = (unsigned long)m->pitch * (unsigned long)m->height;
    if (__dpmi_physical_address_mapping(&fb_map) != 0) {
      fb_map.size = 0;
      return 0;
    }
    memset(&rm, 0, sizeof(rm));
    rm.x.ax = 0x4F02;
    rm.x.bx = (unsigned short)(m->number | 0x4000);
    __dpmi_int(0x10, &rm);
    if (rm.x.ax != 0x004F) {
      __dpmi_free_physical_address_mapping(&fb_map);
      fb_map.size = 0;
      return 0;
    }
    fb = (uint8_t *)fb_map.address;
  }
  cur = *m;
  dac_valid = 0;
  return 1;
}

/* Finds the mode of exactly width x height and bpp bits. Gives NULL
 * when there is no such mode. */
static const dos_mode *find_mode(int width, int height, int bpp) {
  int i;
  load_modes();
  for (i = 0; i < mode_count; i++)
    if (modes[i].width == width && modes[i].height == height && modes[i].bpp == bpp)
      return &modes[i];
  return NULL;
}

/* Finds the smallest mode of at least width x height. It prefers 8
 * bits, then 16 and 32 bits. Gives NULL when there is no such mode. */
static const dos_mode *best_mode(int width, int height) {
  static const int order[] = {8, 16, 32, 24};
  unsigned k;
  int i;
  load_modes();
  for (k = 0; k < sizeof(order) / sizeof(order[0]); k++) {
    const dos_mode *best = NULL;
    for (i = 0; i < mode_count; i++) {
      const dos_mode *m = &modes[i];
      if (m->bpp != order[k] || m->width < width || m->height < height)
        continue;
      if (!best || (long)m->width * m->height < (long)best->width * best->height)
        best = m;
    }
    if (best)
      return best;
  }
  return NULL;
}

/* Sets the video mode nearest to width x height. The screen is the one
 * window of DOS. */
sgfx_hwnd sgfx_plat_create_window(const char *title, int width, int height) {
  const dos_mode *m;
  (void)title;
  if (screen.open)
    return NULL;
  m = best_mode(width, height);
  if (!m || !dos_set(m))
    return NULL;
  screen.open = 1;
  screen.keys.head = screen.keys.tail = 0;
  sgfx_halftone_palette(halftone);
  return &screen;
}

/* Sets the text mode again. */
void sgfx_plat_destroy_window(sgfx_hwnd w) {
  if (!w || !w->open)
    return;
  if (fb_map.size) {
    __dpmi_free_physical_address_mapping(&fb_map);
    fb_map.size = 0;
  }
  bios_mode(0x03);
  w->open = 0;
}

/* Reads the keys of the BIOS into the queue. Gives 1: the screen cannot
 * be closed. */
int sgfx_plat_pump(sgfx_hwnd w) {
  for (;;) {
    union REGS r;
    int k;
    /* The keyboard buffer of the BIOS is empty when its head (40:1Ah)
     * and its tail (40:1Ch) are equal. */
    if (*(volatile uint16_t *)0x41A == *(volatile uint16_t *)0x41C)
      break;
    memset(&r, 0, sizeof(r));
    r.h.ah = 0x10; /* read the key */
    int386(0x16, &r, &r);
    k = r.h.al;
    if (k == 0 || k == 0xE0) {
      switch (r.h.ah) {
      case 0x48:
        k = SGFX_KEY_UP;
        break;
      case 0x50:
        k = SGFX_KEY_DOWN;
        break;
      case 0x4B:
        k = SGFX_KEY_LEFT;
        break;
      case 0x4D:
        k = SGFX_KEY_RIGHT;
        break;
      default:
        k = 0;
        break;
      }
    }
    if (k)
      sgfx_keyq_push(&w->keys, k);
  }
  return 1;
}

/* Gives the next key, or 0. */
int sgfx_plat_read_key(sgfx_hwnd w) {
  sgfx_plat_pump(w);
  return sgfx_keyq_pop(&w->keys);
}

/* Gives the size of the current mode. */
void sgfx_plat_client_size(sgfx_hwnd w, int *width, int *height) {
  (void)w;
  *width = cur.width;
  *height = cur.height;
}

/* Sends the palette pal to the DAC when it is different. The DAC has
 * 6 bits for each color. */
static void load_dac(const sgfx_rgb *pal) {
  int i;
  if (dac_valid && memcmp(dac, pal, sizeof(dac)) == 0)
    return;
  outportb(0x3C8, 0);
  for (i = 0; i < 256; i++) {
    outportb(0x3C9, (unsigned char)(pal[i].r >> 2));
    outportb(0x3C9, (unsigned char)(pal[i].g >> 2));
    outportb(0x3C9, (unsigned char)(pal[i].b >> 2));
  }
  memcpy(dac, pal, sizeof(dac));
  dac_valid = 1;
}

/* Shows the rectangle sr of src in the rectangle dr of the screen. */
int sgfx_plat_present(sgfx_hwnd w, const sgfx_bits *src, const sgfx_irect *sr,
                      const sgfx_irect *dr) {
  sgfx_bits screen_bits;
  sgfx_irect d = *dr;
  uint32_t *tmp;
  int x, y, n;
  (void)w;
  if (!fb)
    return 0;
  screen_bits.bits = fb;
  screen_bits.pitch = cur.pitch;
  screen_bits.width = cur.width;
  screen_bits.height = cur.height;
  screen_bits.fmt = cur.fmt;
  screen_bits.pal = NULL;
  if (cur.bpp == 8 && src->fmt.bpp == 8) {
    /* Same format: copy the indices and load the palette. */
    if (src->pal)
      load_dac(src->pal);
    if (d.w == sr->w && d.h == sr->h)
      sgfx_copy(&screen_bits, d.x, d.y, src, sr, 0, 0, 0);
    else
      sgfx_stretch(&screen_bits, &d, src, sr, 0, 0, 0, 0);
    return 1;
  }
  /* Change the colors: scale to 0x00RRGGBB, then write the pixels of
   * the mode. */
  if (!sgfx_clip_rect(&screen_bits, &d))
    return 1;
  tmp = (uint32_t *)malloc((size_t)dr->w * (size_t)dr->h * 4);
  if (!tmp)
    return 0;
  sgfx_scale_to_rgb(tmp, dr->w, dr->w, dr->h, src, sr);
  if (cur.bpp == 8)
    load_dac(halftone);
  n = sgfx_bytes_pp(&cur.fmt);
  for (y = 0; y < d.h; y++) {
    const uint32_t *s = tmp + (long)(d.y - dr->y + y) * dr->w + (d.x - dr->x);
    uint8_t *p = fb + (long)(d.y + y) * cur.pitch + (long)d.x * n;
    for (x = 0; x < d.w; x++, p += n) {
      uint32_t v = s[x];
      if (cur.bpp == 8) {
        *p = (uint8_t)sgfx_halftone_index((int)(v >> 16) & 0xFF, (int)(v >> 8) & 0xFF,
                                          (int)v & 0xFF, sgfx_dither_level(0, d.x + x, d.y + y));
        continue;
      }
      v = sgfx_rgb_to_pixel(&cur.fmt, NULL, v);
      if (n == 2)
        *(uint16_t *)p = (uint16_t)v;
      else if (n == 4)
        *(uint32_t *)p = v;
      else {
        p[0] = (uint8_t)v;
        p[1] = (uint8_t)(v >> 8);
        p[2] = (uint8_t)(v >> 16);
      }
    }
  }
  free(tmp);
  return 1;
}

/* Sets the video mode of exactly width x height and bpp bits. */
int sgfx_plat_set_mode(sgfx_hwnd w, int width, int height, int bpp) {
  const dos_mode *m = find_mode(width, height, bpp);
  (void)w;
  if (!m)
    return 0;
  if (m->number == cur.number && fb)
    return 1;
  return dos_set(m);
}

/* Sets the mode of the window again: DOS has no desktop, so this does
 * nothing. */
void sgfx_plat_restore_mode(sgfx_hwnd w) {
  (void)w;
}

/* Gives each video mode. */
void sgfx_plat_enum_modes(int (*cb)(void *ctx, int width, int height, int bpp), void *ctx) {
  int i;
  load_modes();
  for (i = 0; i < mode_count; i++)
    if (!cb(ctx, modes[i].width, modes[i].height, modes[i].bpp))
      return;
}

/* Gives the current mode, or 320 x 200 with 8 bits before the first. */
void sgfx_plat_display_mode(int *width, int *height, int *bpp) {
  if (fb) {
    *width = cur.width;
    *height = cur.height;
    *bpp = cur.bpp;
  } else {
    *width = 320;
    *height = 200;
    *bpp = 8;
  }
}

/* Waits for the start of the next vertical retrace (port 3DAh, bit 3). */
void sgfx_plat_wait_vblank(void) {
  long n = 0;
  while ((inportb(0x3DA) & 8) && ++n < 1000000L)
    ;
  n = 0;
  while (!(inportb(0x3DA) & 8) && ++n < 1000000L)
    ;
}

/* Gives the BIOS clock (18.2 ticks for each second) in milliseconds. */
unsigned long sgfx_plat_ticks(void) {
  uint32_t t = *(volatile uint32_t *)0x46C;
  return (unsigned long)t * 549UL / 10UL;
}

/* Gives "vga" for mode 13h, and "vesa" for the other modes. */
const char *sgfx_plat_name(void) {
  return cur.number == 0x13 || !fb ? "vga" : "vesa";
}

/* The DOS back end does not keep the frame. Gives 0. */
int sgfx_plat_frame(sgfx_hwnd w, const uint32_t **pixels, int *width, int *height) {
  (void)w;
  (void)pixels;
  (void)width;
  (void)height;
  return 0;
}
