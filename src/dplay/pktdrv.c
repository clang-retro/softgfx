/* pktdrv.c - the frame driver of the DOS TCP/IP provider: a packet
 * driver (the Packet Driver Specification of FTP Software, 1.09).
 *
 * The packet driver is a real mode program at a software interrupt
 * from 0x60 to 0x80. It calls a receiver in real mode for each frame.
 * This file puts a small receiver into DOS memory. The receiver writes
 * the frames into a ring of 16 slots in the same DOS memory, and the
 * stack takes them from the ring when it polls. Thus the program needs
 * no real mode callback of DPMI.
 *
 * The layout of the DOS memory (one segment):
 *   0x0000  the receiver (real mode code)
 *   0x0080  the frame to send
 *   0x0700  the two Ethernet types (IPv4 and ARP)
 *   0x0710  the Ethernet address
 *   0x07FE  the index of the slot that the receiver writes next
 *   0x0800  16 slots of 0x800 bytes: status (0 free, 1 busy, 2 full),
 *           length, frame
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "ipnet.h"

#if defined(__MSDOS__) && !defined(SGFX_WINDOWS)

#include <dpmi.h>
#include <stdlib.h>
#include <string.h>

#define PD_SEND 0x0080
#define PD_TYPES 0x0700
#define PD_MAC 0x0710
#define PD_WR 0x07FE
#define PD_RING 0x0800
#define PD_SLOT 0x0800
#define PD_SLOTS 16
#define PD_SIZE (PD_RING + PD_SLOT * PD_SLOTS)

/* The receiver, in real mode. The packet driver calls it far:
 *   AX=0, CX=length: gives ES:DI, the buffer for the frame, or 0:0.
 *   AX=1, DS:SI=the buffer: the frame is in the buffer.
 *
 *   recv:   test ax,ax          ; jnz done
 *           cmp cx,0x7FC        ; ja drop
 *           push bx
 *           mov bx,cs:[0x7FE]   ; shl bx,11 ; add bx,0x800
 *           cmp word cs:[bx],2  ; je droppop
 *           mov word cs:[bx],1  ; mov cs:[bx+2],cx
 *           lea di,[bx+4]       ; push cs ; pop es ; pop bx ; retf
 *   droppop: pop bx
 *   drop:   xor di,di ; mov es,di ; retf
 *   done:   mov word cs:[si-4],2
 *           inc word cs:[0x7FE] ; and word cs:[0x7FE],15 ; retf
 */
static const unsigned char pd_receiver[] = {
    0x85, 0xC0, 0x75, 0x2F, 0x81, 0xF9, 0xFC, 0x07, 0x77, 0x24, 0x53, 0x2E, 0x8B, 0x1E,
    0xFE, 0x07, 0xC1, 0xE3, 0x0B, 0x81, 0xC3, 0x00, 0x08, 0x2E, 0x83, 0x3F, 0x02, 0x74,
    0x10, 0x2E, 0xC7, 0x07, 0x01, 0x00, 0x2E, 0x89, 0x4F, 0x02, 0x8D, 0x7F, 0x04, 0x0E,
    0x07, 0x5B, 0xCB, 0x5B, 0x31, 0xFF, 0x8E, 0xC7, 0xCB, 0x2E, 0xC7, 0x44, 0xFC, 0x02,
    0x00, 0x2E, 0xFF, 0x06, 0xFE, 0x07, 0x2E, 0x83, 0x26, 0xFE, 0x07, 0x0F, 0xCB};

/* The packet driver and its DOS memory. */
static struct {
  ipn_ether eth;
  int vector, seg, sel, rd, tried;
  int handle[2];
  volatile unsigned char *mem; /* the DOS memory (linear address) */
  ipn_if nif;
} pd;

/* Calls the packet driver. Gives 0 when the carry flag is clear. */
static int pd_call(__dpmi_regs *r) {
  r->x.ss = r->x.sp = 0;
  if (__dpmi_int(pd.vector, r) != 0)
    return -1;
  return (r->x.flags & 1) ? -1 : 0;
}

/* Gives the interrupt of the packet driver, or 0. */
static int pd_find(void) {
  int v;
  for (v = 0x60; v <= 0x80; v++) {
    volatile uint16_t *ivt = (volatile uint16_t *)(uintptr_t)(v * 4);
    uint32_t lin = ((uint32_t)ivt[1] << 4) + ivt[0];
    if (lin && memcmp((const void *)(uintptr_t)(lin + 3), "PKT DRVR", 8) == 0)
      return v;
  }
  return 0;
}

/* Releases the access types. The packet driver must not call the
 * receiver after the program ends. */
static void pd_release(void) {
  int i;
  for (i = 0; i < 2; i++)
    if (pd.handle[i] >= 0) {
      __dpmi_regs r;
      memset(&r, 0, sizeof(r));
      r.h.ah = 3;
      r.x.bx = (unsigned short)pd.handle[i];
      pd_call(&r);
      pd.handle[i] = -1;
    }
}

/* Sends a frame. */
static int pd_send(ipn_ether *e, const void *frame, int len) {
  __dpmi_regs r;
  (void)e;
  if (len > IPN_FRAME)
    return -1;
  memcpy((void *)(pd.mem + PD_SEND), frame, (size_t)len);
  memset(&r, 0, sizeof(r));
  r.h.ah = 4;
  r.x.ds = (unsigned short)pd.seg;
  r.x.si = PD_SEND;
  r.x.cx = (unsigned short)len;
  return pd_call(&r);
}

/* Takes a frame from the ring. */
static int pd_recv(ipn_ether *e, void *frame, int cap) {
  volatile unsigned char *slot = pd.mem + PD_RING + (uint32_t)pd.rd * PD_SLOT;
  int len;
  (void)e;
  if (slot[0] != 2)
    return -1;
  len = slot[2] | (slot[3] << 8);
  if (len > cap)
    len = cap;
  memcpy(frame, (const void *)(slot + 4), (size_t)len);
  slot[0] = 0;
  pd.rd = (pd.rd + 1) % PD_SLOTS;
  return len;
}

/* Registers the receiver for one Ethernet type. Gives the handle, or
 * -1. */
static int pd_access(int type_ofs) {
  __dpmi_regs r;
  memset(&r, 0, sizeof(r));
  r.h.ah = 2;
  r.h.al = 1; /* DIX Ethernet */
  r.x.bx = 0xFFFF;
  r.h.dl = 0;
  r.x.ds = (unsigned short)pd.seg;
  r.x.si = (unsigned short)type_ofs;
  r.x.cx = 2;
  r.x.es = (unsigned short)pd.seg;
  r.x.di = 0;
  if (pd_call(&r) != 0)
    return -1;
  return r.x.ax;
}

/* Finds the packet driver and opens it. Gives 0 on success. */
static int pd_open(void) {
  __dpmi_regs r;
  pd.handle[0] = pd.handle[1] = -1;
  pd.vector = pd_find();
  if (!pd.vector)
    return -1;
  pd.seg = __dpmi_allocate_dos_memory(PD_SIZE / 16, &pd.sel);
  if (pd.seg <= 0)
    return -1;
  pd.mem = (volatile unsigned char *)(uintptr_t)((uint32_t)pd.seg << 4);
  memset((void *)pd.mem, 0, PD_SIZE);
  memcpy((void *)pd.mem, pd_receiver, sizeof(pd_receiver));
  pd.mem[PD_TYPES] = 0x08;
  pd.mem[PD_TYPES + 1] = 0x00;
  pd.mem[PD_TYPES + 2] = 0x08;
  pd.mem[PD_TYPES + 3] = 0x06;
  pd.handle[0] = pd_access(PD_TYPES);
  pd.handle[1] = pd_access(PD_TYPES + 2);
  atexit(pd_release);
  if (pd.handle[0] < 0 || pd.handle[1] < 0) {
    pd_release();
    return -1;
  }
  memset(&r, 0, sizeof(r));
  r.h.ah = 6;
  r.x.bx = (unsigned short)pd.handle[0];
  r.x.es = (unsigned short)pd.seg;
  r.x.di = PD_MAC;
  r.x.cx = 6;
  if (pd_call(&r) != 0) {
    pd_release();
    return -1;
  }
  memcpy(pd.eth.mac, (const void *)(pd.mem + PD_MAC), 6);
  pd.eth.send = pd_send;
  pd.eth.recv = pd_recv;
  return 0;
}

ipn_if *dp_ipnet_default(void) {
  if (!pd.tried) {
    pd.tried = 1;
    if (pd_open() == 0)
      ipn_init(&pd.nif, &pd.eth);
    else
      pd.vector = 0;
  }
  return pd.vector ? &pd.nif : NULL;
}

#endif
