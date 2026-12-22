/* riff.c - reads RIFF files and builds downloads.
 *
 * The DirectMusic files (DLS collections, and later segments and styles)
 * are RIFF files. These functions read their chunks with explicit
 * little-endian reads, so they operate on all hosts. The download
 * builder makes a DMUS_DOWNLOADINFO structure, its offset table and its
 * parts, in the format that IDirectMusicPortDownload accepts.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dmusic_int.h"

/* The alignment of each part of a download. */
#define PART_ALIGN 8

WORD dm_rd16(const BYTE *p) { return (WORD)(p[0] | (p[1] << 8)); }

DWORD dm_rd32(const BYTE *p) {
  return (DWORD)p[0] | ((DWORD)p[1] << 8) | ((DWORD)p[2] << 16) | ((DWORD)p[3] << 24);
}

WORD dm_rd16be(const BYTE *p) { return (WORD)((p[0] << 8) | p[1]); }

DWORD dm_rd32be(const BYTE *p) {
  return ((DWORD)p[0] << 24) | ((DWORD)p[1] << 16) | ((DWORD)p[2] << 8) | (DWORD)p[3];
}

void dm_riff_open(dm_riff *r, const BYTE *data, DWORD size) {
  r->p = data;
  r->left = size;
}

int dm_riff_next(dm_riff *r, dm_chunk *c) {
  DWORD size;
  if (r->left < 8)
    return 0;
  c->id = dm_rd32(r->p);
  size = dm_rd32(r->p + 4);
  if (size > r->left - 8)
    return 0;
  c->type = 0;
  c->data = r->p + 8;
  c->size = size;
  if (c->id == DM_FOURCC_RIFF || c->id == DM_FOURCC_LIST) {
    if (size < 4)
      return 0;
    c->type = dm_rd32(c->data);
    c->data += 4;
    c->size -= 4;
  }
  /* A chunk with an odd size has a pad byte. */
  size += size & 1;
  if (size > r->left - 8)
    size = r->left - 8;
  r->p += 8 + size;
  r->left -= 8 + size;
  return 1;
}

int dm_riff_find(const dm_chunk *parent, FOURCC id, FOURCC type, dm_chunk *out) {
  dm_riff r;
  dm_riff_open(&r, parent->data, parent->size);
  while (dm_riff_next(&r, out))
    if (out->id == id && (!type || out->type == type))
      return 1;
  return 0;
}

void dm_build_init(dm_build *b) { memset(b, 0, sizeof(*b)); }

void dm_build_free(dm_build *b) {
  free(b->data);
  free(b->table);
  dm_build_init(b);
}

ULONG dm_build_part(dm_build *b, DWORD size) {
  DWORD at = (b->len + PART_ALIGN - 1) & ~(DWORD)(PART_ALIGN - 1);
  if (b->failed)
    return 0;
  if (at + size > b->cap || at + size < at) {
    DWORD cap = b->cap ? b->cap : 256;
    BYTE *d;
    while (cap < at + size && cap < 0x40000000UL)
      cap *= 2;
    if (cap < at + size || !(d = (BYTE *)realloc(b->data, cap))) {
      b->failed = 1;
      return 0;
    }
    b->data = d;
    b->cap = cap;
  }
  if (b->n == b->ncap) {
    DWORD ncap = b->ncap ? b->ncap * 2 : 16;
    ULONG *t = (ULONG *)realloc(b->table, ncap * sizeof(ULONG));
    if (!t) {
      b->failed = 1;
      return 0;
    }
    b->table = t;
    b->ncap = ncap;
  }
  memset(b->data + b->len, 0, at + size - b->len);
  b->len = at + size;
  b->table[b->n] = at;
  return b->n++;
}

void *dm_build_ptr(dm_build *b, ULONG i) { return b->data + b->table[i]; }

HRESULT dm_build_finish(dm_build *b, DWORD type, DWORD id, void **out, DWORD *size) {
  DWORD head, i;
  DMUS_DOWNLOADINFO *info;
  ULONG *table;
  BYTE *d;
  if (b->failed)
    return E_OUTOFMEMORY;
  /* The data starts at an aligned offset after the offset table. */
  head = (DWORD)sizeof(DMUS_DOWNLOADINFO) + b->n * (DWORD)sizeof(ULONG);
  head = (head + PART_ALIGN - 1) & ~(DWORD)(PART_ALIGN - 1);
  d = (BYTE *)calloc(1, head + b->len);
  if (!d)
    return E_OUTOFMEMORY;
  info = (DMUS_DOWNLOADINFO *)(void *)d;
  info->dwDLType = type;
  info->dwDLId = id;
  info->dwNumOffsetTableEntries = b->n;
  info->cbSize = head + b->len;
  table = (ULONG *)(void *)(info + 1);
  for (i = 0; i < b->n; i++)
    table[i] = b->table[i] + head;
  memcpy(d + head, b->data, b->len);
  *out = d;
  *size = head + b->len;
  return S_OK;
}
