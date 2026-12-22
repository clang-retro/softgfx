/* sound_dos.c - the sound device of the DOS back end: a Sound Blaster.
 *
 * The BLASTER environment variable gives the port, the IRQ and the DMA
 * channels (for example "A220 I5 D1 H5 T6"). A Sound Blaster 16 (DSP
 * version 4) plays 16-bit stereo through the 16-bit DMA channel. An
 * older card (DSP version 2 or 3) plays 8-bit mono. The DMA buffer is a
 * ring in conventional memory that the card plays again and again (auto
 * initialize mode). softgfx reads the DMA count register to find the
 * play position. It writes silence over the played part of the ring, so
 * that the card plays silence when the program stops writing.
 *
 * A small interrupt handler acknowledges the interrupt of the card at
 * the end of each half of the ring.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <dos.h>
#include <dpmi.h>
#include <stdlib.h>
#include <string.h>

#include "../sgfx_int.h"

#define RING_BYTES 16384L

static int sb_port, sb_irq = -1, sb_dma8 = -1, sb_dma16 = -1;
static int use16; /* 16-bit samples through the 16-bit channel */
static int dma;   /* the channel that plays */
static int is_open;
static uint8_t *ring; /* the ring in conventional memory */
static uint32_t ring_phys;
static int ring_sel;
static long ring_bytes, frame_bytes;
static long play_pos, write_pos, queued; /* in bytes */
static int silence;
static char name[32];

/* The interrupt handler: it reads the acknowledge port of the card and
 * ends the interrupt. */
uint16_t sgfx_dos_sb_ack;
uint8_t sgfx_dos_sb_slave;
void sgfx_dos_sb_irq(void);
__asm__(".text\n"
        ".globl sgfx_dos_sb_irq\n"
        "sgfx_dos_sb_irq:\n"
        "  pushl %eax\n"
        "  pushl %edx\n"
        "  movw %cs:sgfx_dos_sb_ack, %dx\n"
        "  inb %dx, %al\n"
        "  movb $0x20, %al\n"
        "  cmpb $0, %cs:sgfx_dos_sb_slave\n"
        "  je 1f\n"
        "  outb %al, $0xA0\n"
        "1:\n"
        "  outb %al, $0x20\n"
        "  popl %edx\n"
        "  popl %eax\n"
        "  iret\n");

static __dpmi_paddr old_irq;
static int irq_hooked, old_mask;

/* Gives the interrupt vector of IRQ n. */
static int irq_vector(int n) {
  return n < 8 ? 8 + n : 0x70 + n - 8;
}

/* Writes a byte to the DSP. */
static void dsp_write(int v) {
  long i;
  for (i = 0; i < 65536L && (inportb(sb_port + 0xC) & 0x80); i++)
    ;
  outportb(sb_port + 0xC, (unsigned char)v);
}

/* Reads a byte from the DSP, or gives -1. */
static int dsp_read(void) {
  long i;
  for (i = 0; i < 65536L; i++)
    if (inportb(sb_port + 0xE) & 0x80)
      return inportb(sb_port + 0xA);
  return -1;
}

/* Resets the DSP. Gives 1 when the card answers. */
static int dsp_reset(void) {
  int i;
  outportb(sb_port + 6, 1);
  for (i = 0; i < 32; i++)
    inportb(sb_port + 6);
  outportb(sb_port + 6, 0);
  for (i = 0; i < 16; i++)
    if (dsp_read() == 0xAA)
      return 1;
  return 0;
}

/* Reads the BLASTER variable. Gives 1 when it has a port. */
static int read_blaster(void) {
  const char *s = getenv("BLASTER");
  if (!s)
    return 0;
  sb_port = 0;
  while (*s) {
    char c = *s++;
    if (c == 'A' || c == 'a')
      sb_port = (int)strtol(s, NULL, 16);
    else if (c == 'I' || c == 'i')
      sb_irq = (int)strtol(s, NULL, 10);
    else if (c == 'D' || c == 'd')
      sb_dma8 = (int)strtol(s, NULL, 10);
    else if (c == 'H' || c == 'h')
      sb_dma16 = (int)strtol(s, NULL, 10);
  }
  return sb_port != 0;
}

/* Programs DMA channel ch to read the ring again and again. */
static void dma_start(int ch) {
  static const int page8[4] = {0x87, 0x83, 0x81, 0x82};
  static const int page16[4] = {0x8F, 0x8B, 0x89, 0x8A};
  if (ch < 4) {
    uint32_t count = (uint32_t)ring_bytes - 1;
    outportb(0x0A, (unsigned char)(4 | ch));
    outportb(0x0C, 0);
    outportb(0x0B, (unsigned char)(0x58 | ch));
    outportb(ch * 2, (unsigned char)(ring_phys & 0xFF));
    outportb(ch * 2, (unsigned char)((ring_phys >> 8) & 0xFF));
    outportb(page8[ch], (unsigned char)((ring_phys >> 16) & 0xFF));
    outportb(ch * 2 + 1, (unsigned char)(count & 0xFF));
    outportb(ch * 2 + 1, (unsigned char)((count >> 8) & 0xFF));
    outportb(0x0A, (unsigned char)ch);
  } else {
    int c = ch - 4;
    uint32_t addr = ring_phys >> 1, count = (uint32_t)ring_bytes / 2 - 1;
    outportb(0xD4, (unsigned char)(4 | c));
    outportb(0xD8, 0);
    outportb(0xD6, (unsigned char)(0x58 | c));
    outportb(0xC0 + c * 4, (unsigned char)(addr & 0xFF));
    outportb(0xC0 + c * 4, (unsigned char)((addr >> 8) & 0xFF));
    outportb(page16[c], (unsigned char)((ring_phys >> 16) & 0xFE));
    outportb(0xC2 + c * 4, (unsigned char)(count & 0xFF));
    outportb(0xC2 + c * 4, (unsigned char)((count >> 8) & 0xFF));
    outportb(0xD4, (unsigned char)c);
  }
}

/* Masks DMA channel ch. */
static void dma_stop(int ch) {
  if (ch < 4)
    outportb(0x0A, (unsigned char)(4 | ch));
  else
    outportb(0xD4, (unsigned char)(4 | (ch - 4)));
}

/* Gives the byte of the ring that the DMA channel reads now. */
static long dma_pos(void) {
  int port, ff, i;
  long rem = 0, last = -1;
  if (dma < 4) {
    port = dma * 2 + 1;
    ff = 0x0C;
  } else {
    port = 0xC2 + (dma - 4) * 4;
    ff = 0xD8;
  }
  /* Read the counter until two readings are near (it changes while it
   * is read). */
  for (i = 0; i < 4; i++) {
    long lo, hi;
    outportb(ff, 0);
    lo = inportb(port);
    hi = inportb(port);
    rem = ((hi << 8) | lo) + 1;
    if (last >= 0 && labs(rem - last) < 4)
      break;
    last = rem;
  }
  if (dma >= 4)
    rem *= 2;
  rem = ring_bytes - rem;
  if (rem < 0 || rem >= ring_bytes)
    rem = 0;
  return rem - rem % frame_bytes;
}

/* Sets the interrupt handler of the card and unmasks its IRQ. */
static void hook_irq(void) {
  __dpmi_paddr p;
  uint16_t cs;
  int mask_port;
  if (sb_irq < 2 || sb_irq > 15 || irq_hooked)
    return;
  __asm__ volatile("movw %%cs, %0" : "=r"(cs));
  sgfx_dos_sb_ack = (uint16_t)(sb_port + (use16 ? 0xF : 0xE));
  sgfx_dos_sb_slave = (uint8_t)(sb_irq >= 8);
  if (__dpmi_get_protected_mode_interrupt_vector(irq_vector(sb_irq), &old_irq) != 0)
    return;
  p.offset32 = (unsigned long)(uintptr_t)&sgfx_dos_sb_irq;
  p.selector = cs;
  if (__dpmi_set_protected_mode_interrupt_vector(irq_vector(sb_irq), &p) != 0)
    return;
  irq_hooked = 1;
  mask_port = sb_irq < 8 ? 0x21 : 0xA1;
  old_mask = inportb(mask_port);
  outportb(mask_port, (unsigned char)(old_mask & ~(1 << (sb_irq & 7))));
}

/* Sets the old interrupt handler and the old mask again. */
static void unhook_irq(void) {
  if (!irq_hooked)
    return;
  outportb(sb_irq < 8 ? 0x21 : 0xA1, (unsigned char)old_mask);
  __dpmi_set_protected_mode_interrupt_vector(irq_vector(sb_irq), &old_irq);
  irq_hooked = 0;
}

/* Stops the card at the end of the program. */
static void sb_atexit(void) {
  sgfx_plat_audio_close();
}

/* Finds the card and starts it with the format f, or the nearest format
 * that the card supports. */
int sgfx_plat_audio_open(sgfx_audio_fmt *f) {
  static int atexit_set;
  int seg, hi, lo;
  long half;
  if (is_open)
    sgfx_plat_audio_close();
  if (!read_blaster() || !dsp_reset())
    return 0;
  dsp_write(0xE1);
  hi = dsp_read();
  lo = dsp_read();
  if (hi < 2)
    return 0;
  use16 = hi >= 4 && sb_dma16 >= 5 && sb_dma16 <= 7;
  if (!use16 && (sb_dma8 < 0 || sb_dma8 > 3))
    return 0;
  if (use16) {
    f->bits = 16;
    f->rate = f->rate > 44100 ? 44100 : f->rate < 5000 ? 5000 : f->rate;
  } else {
    int tc;
    f->bits = 8;
    f->channels = 1;
    f->rate = f->rate > 22050 ? 22050 : f->rate < 4000 ? 4000 : f->rate;
    tc = 256 - (int)(1000000L / f->rate);
    f->rate = 1000000L / (256 - tc);
  }
  frame_bytes = (long)(f->bits / 8) * f->channels;
  ring_bytes = RING_BYTES - RING_BYTES % (frame_bytes * 2);
  /* Twice the size, so that an aligned ring fits: an aligned ring does
   * not cross a 64 KiB page. */
  if (!ring) {
    seg = __dpmi_allocate_dos_memory((int)(RING_BYTES * 2 / 16), &ring_sel);
    if (seg <= 0)
      return 0;
    ring_phys = ((uint32_t)seg * 16 + RING_BYTES - 1) & ~(uint32_t)(RING_BYTES - 1);
    ring = (uint8_t *)(uintptr_t)ring_phys;
  }
  silence = f->bits == 8 ? 0x80 : 0;
  memset(ring, silence, (size_t)RING_BYTES);
  dma = use16 ? sb_dma16 : sb_dma8;
  play_pos = write_pos = queued = 0;
  hook_irq();
  dma_start(dma);
  half = ring_bytes / 2 / (use16 ? 2 : 1); /* the samples of half a ring */
  dsp_write(0xD1);                         /* the speaker on */
  if (use16) {
    dsp_write(0x41);
    dsp_write((int)(f->rate >> 8) & 0xFF);
    dsp_write((int)f->rate & 0xFF);
    dsp_write(0xB6);
    dsp_write(f->channels == 2 ? 0x30 : 0x10);
    dsp_write((int)(half - 1) & 0xFF);
    dsp_write((int)((half - 1) >> 8) & 0xFF);
    strcpy(name, "Sound Blaster 16");
  } else {
    dsp_write(0x40);
    dsp_write(256 - (int)(1000000L / f->rate));
    dsp_write(0x48);
    dsp_write((int)(half - 1) & 0xFF);
    dsp_write((int)((half - 1) >> 8) & 0xFF);
    dsp_write(0x1C);
    strcpy(name, "Sound Blaster");
  }
  (void)lo;
  is_open = 1;
  if (!atexit_set) {
    atexit(sb_atexit);
    atexit_set = 1;
  }
  return 1;
}

/* Stops the card, the DMA channel and the interrupt handler. */
void sgfx_plat_audio_close(void) {
  if (!is_open)
    return;
  if (use16) {
    dsp_write(0xD5);
    dsp_write(0xD9);
  } else {
    dsp_write(0xD0);
    dsp_write(0xDA);
  }
  dsp_write(0xD3);
  dma_stop(dma);
  unhook_irq();
  dsp_reset();
  is_open = 0;
}

/* Reads the play position, removes the played bytes from the queue and
 * writes silence over them. When the card played all the queue, the
 * writes start again after the play position. */
static void advance(void) {
  long p = dma_pos(), d = p - play_pos;
  if (d < 0)
    d += ring_bytes;
  if (d) {
    if (play_pos + d <= ring_bytes) {
      memset(ring + play_pos, silence, (size_t)d);
    } else {
      memset(ring + play_pos, silence, (size_t)(ring_bytes - play_pos));
      memset(ring, silence, (size_t)(d - (ring_bytes - play_pos)));
    }
  }
  play_pos = p;
  queued -= d;
  if (queued < 0) {
    queued = 0;
    write_pos = (p + 4 * frame_bytes) % ring_bytes;
  }
}

/* Gives the free frames of the ring. A gap of 8 frames stays free. */
long sgfx_plat_audio_space(void) {
  long n;
  if (!is_open)
    return 0;
  advance();
  n = ring_bytes - queued - 8 * frame_bytes;
  return n > 0 ? n / frame_bytes : 0;
}

/* Gives the frames that the card did not play. */
long sgfx_plat_audio_queued(void) {
  if (!is_open)
    return 0;
  advance();
  return queued / frame_bytes;
}

/* Copies frames into the ring after the last frames. */
void sgfx_plat_audio_write(const void *data, long frames) {
  const uint8_t *src = (const uint8_t *)data;
  long bytes = frames * frame_bytes;
  if (!is_open)
    return;
  while (bytes > 0) {
    long n = ring_bytes - write_pos;
    if (n > bytes)
      n = bytes;
    memcpy(ring + write_pos, src, (size_t)n);
    src += n;
    bytes -= n;
    write_pos = (write_pos + n) % ring_bytes;
    queued += n;
  }
}

/* Gives the name of the card. */
const char *sgfx_plat_audio_name(void) {
  return name[0] ? name : "Sound Blaster";
}

/* This back end has no input device. */
int sgfx_plat_capture_open(sgfx_audio_fmt *f) {
  (void)f;
  return 0;
}

/* This back end has no input device. */
void sgfx_plat_capture_close(void) {
}

/* This back end has no input device. */
long sgfx_plat_capture_read(void *data, long max) {
  (void)data;
  (void)max;
  return 0;
}

/* This back end has no input device. */
const char *sgfx_plat_capture_name(void) {
  return NULL;
}
