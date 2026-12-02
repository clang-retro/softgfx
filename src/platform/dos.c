/* dos.c - the display back end of 32-bit DOS (i386-pc-msdos). The
 * window is the full screen. It uses VGA mode 13h for 320 x 200 with
 * 8 bits, and VESA modes with a linear frame buffer for the other
 * sizes. The keyboard is read through INT 16h.
 *
 * Input: while DirectInput is open, a handler of IRQ 1 (INT 9) records
 * the scan codes of the keyboard and then calls the old handler. The
 * mouse comes from the INT 33h driver, the joysticks from the game port
 * (port 201h).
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

/* Input. The handler of IRQ 1 is written in assembly: it loads the data
 * segment of the program, reads port 60h into a ring and jumps to the
 * old handler (which reads the port again for the BIOS and ends the
 * interrupt). */
volatile uint8_t sgfx_dos_kbd_ring[64];
volatile uint32_t sgfx_dos_kbd_head;
__dpmi_paddr sgfx_dos_old_kbd;
uint16_t sgfx_dos_ds;
void sgfx_dos_kbd_irq(void);

__asm__(".text\n"
        ".globl sgfx_dos_kbd_irq\n"
        "sgfx_dos_kbd_irq:\n"
        "  pushl %eax\n"
        "  pushl %ebx\n"
        "  pushw %ds\n"
        "  movw %cs:sgfx_dos_ds, %ax\n"
        "  movw %ax, %ds\n"
        "  inb $0x60, %al\n"
        "  movl sgfx_dos_kbd_head, %ebx\n"
        "  movb %al, sgfx_dos_kbd_ring(%ebx)\n"
        "  incl %ebx\n"
        "  andl $63, %ebx\n"
        "  movl %ebx, sgfx_dos_kbd_head\n"
        "  popw %ds\n"
        "  popl %ebx\n"
        "  popl %eax\n"
        "  ljmpl *%cs:sgfx_dos_old_kbd\n");

static uint32_t kbd_tail;
static int kbd_hooked;
static int kbd_prefix; /* 0, 0xE0, or the count of the 0xE1 bytes */
static int mouse_ok, mouse_wheel;

/* Sets the old handler of IRQ 1 again. */
static void dos_unhook_kbd(void) {
  if (!kbd_hooked)
    return;
  __dpmi_set_protected_mode_interrupt_vector(9, &sgfx_dos_old_kbd);
  kbd_hooked = 0;
}

/* Sets the handler of IRQ 1. */
static void dos_hook_kbd(void) {
  __dpmi_paddr p;
  uint16_t cs, ds;
  if (kbd_hooked)
    return;
  __asm__ volatile("movw %%cs, %0" : "=r"(cs));
  __asm__ volatile("movw %%ds, %0" : "=r"(ds));
  sgfx_dos_ds = ds;
  if (__dpmi_get_protected_mode_interrupt_vector(9, &sgfx_dos_old_kbd) != 0)
    return;
  kbd_tail = sgfx_dos_kbd_head;
  kbd_prefix = 0;
  p.offset32 = (unsigned long)(uintptr_t)&sgfx_dos_kbd_irq;
  p.selector = cs;
  if (__dpmi_set_protected_mode_interrupt_vector(9, &p) != 0)
    return;
  kbd_hooked = 1;
}

/* Sends the scan codes of the ring to the input core. A code with the
 * prefix 0xE0 gets 0x80; bit 7 of a code is the release. The Pause key
 * sends 0xE1 1D 45 E1 9D C5. */
static void dos_poll_kbd(void) {
  while (kbd_tail != sgfx_dos_kbd_head) {
    int c = sgfx_dos_kbd_ring[kbd_tail];
    kbd_tail = (kbd_tail + 1) & 63;
    if (kbd_prefix >= 1 && kbd_prefix <= 5) {
      /* The bytes of Pause after 0xE1. */
      if (++kbd_prefix == 3) {
        sgfx_input_key(0xC5, 1);
        sgfx_input_key(0xC5, 0);
      }
      if (kbd_prefix == 6 || (kbd_prefix == 3 && c != 0x45))
        kbd_prefix = 0;
      continue;
    }
    if (c == 0xE0) {
      kbd_prefix = 0xE0;
      continue;
    }
    if (c == 0xE1) {
      kbd_prefix = 1;
      continue;
    }
    if (kbd_prefix == 0xE0) {
      kbd_prefix = 0;
      /* The keyboard sends E0 2A and E0 36 around some keys: no key. */
      if ((c & 0x7F) == 0x2A || (c & 0x7F) == 0x36)
        continue;
      sgfx_input_key((c & 0x7F) | 0x80, !(c & 0x80));
      continue;
    }
    sgfx_input_key(c & 0x7F, !(c & 0x80));
  }
}

/* Calls the mouse driver (INT 33h) with ax and gives the registers. */
static void mouse_call(int ax, __dpmi_regs *rm) {
  memset(rm, 0, sizeof(*rm));
  rm->x.ax = (unsigned short)ax;
  __dpmi_int(0x33, rm);
}

/* Finds the mouse driver and its wheel. */
static void dos_mouse_open(void) {
  __dpmi_regs rm;
  /* The vector of INT 33h must not be 0. */
  if (*(volatile uint32_t *)(0x33 * 4) == 0)
    return;
  mouse_call(0x0000, &rm);
  mouse_ok = rm.x.ax == 0xFFFF;
  if (!mouse_ok)
    return;
  mouse_call(0x0011, &rm); /* the wheel API of CuteMouse */
  mouse_wheel = rm.x.ax == 0x574D;
  mouse_call(0x000B, &rm); /* clears the motion counters */
}

/* Reads the movement and the buttons of the mouse. */
static void dos_poll_mouse(void) {
  __dpmi_regs rm;
  int bx;
  if (!mouse_ok)
    return;
  mouse_call(0x000B, &rm);
  sgfx_input_mouse_move((short)rm.x.cx, (short)rm.x.dx, 0);
  mouse_call(0x0003, &rm);
  bx = rm.x.bx;
  sgfx_input_mouse_button(0, bx & 1);
  sgfx_input_mouse_button(1, (bx >> 1) & 1);
  sgfx_input_mouse_button(2, (bx >> 2) & 1);
  if (mouse_wheel && (signed char)rm.h.bh)
    sgfx_input_mouse_move(0, 0, -120L * (signed char)rm.h.bh);
}

/* The game port: two joysticks with two axes and two buttons. */
#define PORT_LIMIT 20000
static int joy_ok[2];
static long joy_lo[2][2], joy_mid[2][2], joy_hi[2][2];

/* Reads the four timers of the game port. Gives the loop counts in
 * count[] (PORT_LIMIT when a timer did not end) and the buttons. */
static int read_port(long count[4]) {
  int i, bits, left = 0x0F;
  for (i = 0; i < 4; i++)
    count[i] = PORT_LIMIT;
  _disable();
  outportb(0x201, 0xFF);
  for (i = 0; i < PORT_LIMIT && left; i++) {
    int k;
    bits = inportb(0x201);
    for (k = 0; k < 4; k++)
      if ((left & (1 << k)) && !(bits & (1 << k))) {
        count[k] = i;
        left &= ~(1 << k);
      }
  }
  _enable();
  return ~inportb(0x201) >> 4 & 0x0F;
}

/* Finds the joysticks of the game port. The first reading is the
 * center. */
static void dos_joy_open(void) {
  long c[4];
  int j, a;
  read_port(c);
  for (j = 0; j < 2; j++) {
    joy_ok[j] = c[j * 2] < PORT_LIMIT && c[j * 2 + 1] < PORT_LIMIT;
    if (!joy_ok[j])
      continue;
    for (a = 0; a < 2; a++) {
      long m = c[j * 2 + a];
      joy_mid[j][a] = m > 0 ? m : 1;
      joy_lo[j][a] = 0;
      joy_hi[j][a] = m * 2 + 1;
    }
    sgfx_input_joy_attach(j, "Game port joystick", 2, 2, 0);
  }
}

/* Reads the game port. The range of each axis grows with the values
 * that it sees. */
static void dos_joy_poll(void) {
  long c[4];
  int j, a, buttons;
  if (!joy_ok[0] && !joy_ok[1])
    return;
  buttons = read_port(c);
  for (j = 0; j < 2; j++) {
    if (!joy_ok[j])
      continue;
    for (a = 0; a < 2; a++) {
      long v = c[j * 2 + a], mid = joy_mid[j][a], pos;
      if (v >= PORT_LIMIT)
        continue;
      if (v < joy_lo[j][a])
        joy_lo[j][a] = v;
      if (v > joy_hi[j][a])
        joy_hi[j][a] = v;
      if (v < mid)
        pos = mid > joy_lo[j][a] ? (v - mid) * 32768L / (mid - joy_lo[j][a]) : 0;
      else
        pos = joy_hi[j][a] > mid ? (v - mid) * 32767L / (joy_hi[j][a] - mid) : 0;
      sgfx_input_joy_axis(j, a, pos);
    }
    sgfx_input_joy_button(j, 0, (buttons >> (j * 2)) & 1);
    sgfx_input_joy_button(j, 1, (buttons >> (j * 2 + 1)) & 1);
  }
}

/* Starts the input devices. */
void sgfx_plat_input_open(void) {
  static int exit_done;
  dos_hook_kbd();
  if (!exit_done) {
    /* A program that ends without Release must not leave the handler. */
    atexit(dos_unhook_kbd);
    exit_done = 1;
  }
  dos_mouse_open();
  dos_joy_open();
}

/* Stops the input devices: sets the old keyboard handler again. */
void sgfx_plat_input_close(void) {
  dos_unhook_kbd();
}

/* Reads the keyboard, the mouse and the joysticks. */
void sgfx_plat_input_poll(sgfx_hwnd w) {
  (void)w;
  dos_poll_kbd();
  dos_poll_mouse();
  dos_joy_poll();
}
