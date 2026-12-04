/* wicdecode.c - the decoder object of the softgfx WIC.
 *
 * One decoder object reads BMP and PNG files. Initialize reads all the
 * stream from its current position and decodes the image. The image
 * has one frame.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "wic_int.h"

static const IWICBitmapDecoderVtbl wicdecoder_vtbl;

/* A decoder. */
typedef struct wic_dec {
  const IWICBitmapDecoderVtbl *lpVtbl;
  LONG ref;
  const GUID *want; /* the container format of CreateDecoder, or NULL */
  const GUID *container;
  int ready;
  wic_image img;
} wic_dec;

/* Reads all the bytes from the current position of a stream. */
HRESULT wic_read_stream(IStream *s, uint8_t **data, size_t *size) {
  size_t cap = 65536, len = 0;
  uint8_t *buf = (uint8_t *)malloc(cap);
  *data = NULL;
  *size = 0;
  if (!buf)
    return E_OUTOFMEMORY;
  for (;;) {
    ULONG got = 0;
    HRESULT hr;
    if (len == cap) {
      uint8_t *m;
      if (cap >= WIC_MAX_BYTES) {
        free(buf);
        return WINCODEC_ERR_IMAGESIZEOUTOFRANGE;
      }
      m = (uint8_t *)realloc(buf, cap * 2);
      if (!m) {
        free(buf);
        return E_OUTOFMEMORY;
      }
      buf = m;
      cap *= 2;
    }
    hr = ISequentialStream_Read((ISequentialStream *)s, buf + len, (ULONG)(cap - len), &got);
    if (FAILED(hr)) {
      free(buf);
      return WINCODEC_ERR_STREAMREAD;
    }
    len += got;
    if (!got || len < cap)
      break;
  }
  *data = buf;
  *size = len;
  return S_OK;
}

/* Gives the container format of data, or NULL. */
static const GUID *container_of(const uint8_t *d, size_t n) {
  if (wic_is_bmp(d, n))
    return &GUID_ContainerFormatBmp;
  if (wic_is_png(d, n))
    return &GUID_ContainerFormatPng;
  return NULL;
}

/* Makes a decoder. */
HRESULT wic_decoder_create(const GUID *container, IWICBitmapDecoder **out) {
  wic_dec *d;
  *out = NULL;
  if (container && !wic_guid_eq(container, &GUID_ContainerFormatBmp) &&
      !wic_guid_eq(container, &GUID_ContainerFormatPng))
    return WINCODEC_ERR_COMPONENTNOTFOUND;
  d = (wic_dec *)calloc(1, sizeof(*d));
  if (!d)
    return E_OUTOFMEMORY;
  d->lpVtbl = &wicdecoder_vtbl;
  d->ref = 1;
  d->want = !container ? NULL
            : wic_guid_eq(container, &GUID_ContainerFormatBmp) ? &GUID_ContainerFormatBmp
                                                                 : &GUID_ContainerFormatPng;
  *out = (IWICBitmapDecoder *)d;
  return S_OK;
}

/* Gives the interfaces of a decoder. */
static HRESULT dec_QueryInterface(IUnknown *This, REFIID riid, void **ppv) {
  static const IID *const ids[] = {&IID_IWICBitmapDecoder, NULL};
  if (!ppv)
    return E_INVALIDARG;
  if (!d2d_iid_in(riid, ids)) {
    *ppv = NULL;
    return E_NOINTERFACE;
  }
  *ppv = This;
  ((wic_dec *)This)->ref++;
  return S_OK;
}

/* Adds a reference. */
static ULONG dec_AddRef(IUnknown *This) {
  return (ULONG)++((wic_dec *)This)->ref;
}

/* Removes a reference. Frees the decoder and its image at 0. */
static ULONG dec_Release(IUnknown *This) {
  wic_dec *d = (wic_dec *)This;
  LONG r = --d->ref;
  if (!r) {
    free(d->img.px);
    free(d);
  }
  return (ULONG)r;
}

/* Tells if the decoder can read a stream. The position of the stream
 * does not change. */
static HRESULT dec_QueryCapability(IWICBitmapDecoder *This, IStream *s, DWORD *cap) {
  wic_dec *d = (wic_dec *)This;
  uint8_t head[16];
  ULONG got = 0;
  LARGE_INTEGER back;
  const GUID *c;
  if (!s || !cap)
    return E_INVALIDARG;
  *cap = 0;
  if (FAILED(ISequentialStream_Read((ISequentialStream *)s, head, sizeof(head), &got)))
    return WINCODEC_ERR_STREAMREAD;
  back.QuadPart = -(int64_t)got;
  IStream_Seek(s, back, STREAM_SEEK_CUR, NULL);
  c = container_of(head, got);
  if (c && (!d->want || wic_guid_eq(c, d->want)))
    *cap = WICBitmapDecoderCapabilityCanDecodeAllImages;
  return S_OK;
}

/* Reads and decodes the image of a stream. */
static HRESULT dec_Initialize(IWICBitmapDecoder *This, IStream *s, WICDecodeOptions opt) {
  wic_dec *d = (wic_dec *)This;
  uint8_t *data;
  size_t n;
  const GUID *c;
  HRESULT hr;
  (void)opt;
  if (!s)
    return E_INVALIDARG;
  if (d->ready)
    return WINCODEC_ERR_WRONGSTATE;
  hr = wic_read_stream(s, &data, &n);
  if (FAILED(hr))
    return hr;
  c = container_of(data, n);
  if (!c || (d->want && !wic_guid_eq(c, d->want))) {
    free(data);
    return WINCODEC_ERR_UNKNOWNIMAGEFORMAT;
  }
  hr = c == &GUID_ContainerFormatBmp ? wic_decode_bmp(data, n, &d->img) : wic_decode_png(data, n, &d->img);
  free(data);
  if (FAILED(hr))
    return hr;
  d->container = c;
  d->ready = 1;
  return S_OK;
}

/* Gives the container format. */
static HRESULT dec_GetContainerFormat(IWICBitmapDecoder *This, GUID *out) {
  wic_dec *d = (wic_dec *)This;
  if (!out)
    return E_INVALIDARG;
  if (!d->container && !d->want)
    return WINCODEC_ERR_NOTINITIALIZED;
  *out = d->container ? *d->container : *d->want;
  return S_OK;
}

/* Gives the decoder information: softgfx does not have it. */
static HRESULT dec_GetDecoderInfo(IWICBitmapDecoder *This, IWICBitmapDecoderInfo **out) {
  (void)This;
  if (out)
    *out = NULL;
  return E_NOTIMPL;
}

/* Copies the palette of the container: BMP and PNG files have only
 * the palettes of their frames. */
static HRESULT dec_CopyPalette(IWICBitmapDecoder *This, IWICPalette *p) {
  (void)This;
  (void)p;
  return WINCODEC_ERR_PALETTEUNAVAILABLE;
}

/* Gives the metadata of the container: softgfx has none. */
static HRESULT dec_GetMetadataQueryReader(IWICBitmapDecoder *This, IWICMetadataQueryReader **out) {
  (void)This;
  if (out)
    *out = NULL;
  return WINCODEC_ERR_UNSUPPORTEDOPERATION;
}

/* Gives the preview image: the files have none. */
static HRESULT dec_GetPreview(IWICBitmapDecoder *This, IWICBitmapSource **out) {
  (void)This;
  if (out)
    *out = NULL;
  return WINCODEC_ERR_UNSUPPORTEDOPERATION;
}

/* Gives the color contexts: softgfx has none. */
static HRESULT dec_GetColorContexts(IWICBitmapDecoder *This, UINT n, IWICColorContext **c, UINT *actual) {
  (void)This;
  (void)n;
  (void)c;
  if (!actual)
    return E_INVALIDARG;
  *actual = 0;
  return S_OK;
}

/* Gives the thumbnail: the files have none. */
static HRESULT dec_GetThumbnail(IWICBitmapDecoder *This, IWICBitmapSource **out) {
  (void)This;
  if (out)
    *out = NULL;
  return WINCODEC_ERR_CODECNOTHUMBNAIL;
}

/* Gives the number of frames: 1. */
static HRESULT dec_GetFrameCount(IWICBitmapDecoder *This, UINT *count) {
  wic_dec *d = (wic_dec *)This;
  if (!count)
    return E_INVALIDARG;
  if (!d->ready)
    return WINCODEC_ERR_NOTINITIALIZED;
  *count = 1;
  return S_OK;
}

/* Gives the frame: only index 0. */
static HRESULT dec_GetFrame(IWICBitmapDecoder *This, UINT index, IWICBitmapFrameDecode **out) {
  wic_dec *d = (wic_dec *)This;
  if (!out)
    return E_INVALIDARG;
  *out = NULL;
  if (!d->ready)
    return WINCODEC_ERR_NOTINITIALIZED;
  if (index != 0)
    return WINCODEC_ERR_FRAMEMISSING;
  return wic_frame_create(&d->img, (IUnknown *)This, out);
}

#include "wic_thunks_decoder.h"
