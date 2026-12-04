/* wic_thunks_source.h - the vtables of softgfx WIC objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls src_QueryInterface for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_QueryInterface(IWICBitmap *This, REFIID riid, void **ppvObject) {
  return src_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls src_AddRef for IWICBitmap. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicbitmap_AddRef(IWICBitmap *This) {
  return src_AddRef((IUnknown *)This);
}
/* Calls src_Release for IWICBitmap. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicbitmap_Release(IWICBitmap *This) {
  return src_Release((IUnknown *)This);
}
/* Calls src_GetSize for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_GetSize(IWICBitmap *This, UINT *puiWidth, UINT *puiHeight) {
  return src_GetSize((IWICBitmapSource *)This, puiWidth, puiHeight);
}
/* Calls src_GetPixelFormat for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_GetPixelFormat(IWICBitmap *This, WICPixelFormatGUID *pPixelFormat) {
  return src_GetPixelFormat((IWICBitmapSource *)This, pPixelFormat);
}
/* Calls src_GetResolution for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_GetResolution(IWICBitmap *This, double *pDpiX, double *pDpiY) {
  return src_GetResolution((IWICBitmapSource *)This, pDpiX, pDpiY);
}
/* Calls src_CopyPalette for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_CopyPalette(IWICBitmap *This, IWICPalette *pIPalette) {
  return src_CopyPalette((IWICBitmapSource *)This, pIPalette);
}
/* Calls src_CopyPixels for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_CopyPixels(IWICBitmap *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer) {
  return src_CopyPixels((IWICBitmapSource *)This, prc, cbStride, cbBufferSize, pbBuffer);
}
/* Calls bm_Lock for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_Lock(IWICBitmap *This, const WICRect *prcLock, DWORD flags, IWICBitmapLock **ppILock) {
  return bm_Lock((IWICBitmap *)This, prcLock, flags, ppILock);
}
/* Calls bm_SetPalette for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_SetPalette(IWICBitmap *This, IWICPalette *pIPalette) {
  return bm_SetPalette((IWICBitmap *)This, pIPalette);
}
/* Calls bm_SetResolution for IWICBitmap. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicbitmap_SetResolution(IWICBitmap *This, double dpiX, double dpiY) {
  return bm_SetResolution((IWICBitmap *)This, dpiX, dpiY);
}
static const IWICBitmapVtbl wicbitmap_vtbl = {
    wicbitmap_QueryInterface,
    wicbitmap_AddRef,
    wicbitmap_Release,
    wicbitmap_GetSize,
    wicbitmap_GetPixelFormat,
    wicbitmap_GetResolution,
    wicbitmap_CopyPalette,
    wicbitmap_CopyPixels,
    wicbitmap_Lock,
    wicbitmap_SetPalette,
    wicbitmap_SetResolution,
};

/* Calls src_QueryInterface for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_QueryInterface(IWICBitmapFrameDecode *This, REFIID riid, void **ppvObject) {
  return src_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls src_AddRef for IWICBitmapFrameDecode. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicframe_AddRef(IWICBitmapFrameDecode *This) {
  return src_AddRef((IUnknown *)This);
}
/* Calls src_Release for IWICBitmapFrameDecode. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicframe_Release(IWICBitmapFrameDecode *This) {
  return src_Release((IUnknown *)This);
}
/* Calls src_GetSize for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_GetSize(IWICBitmapFrameDecode *This, UINT *puiWidth, UINT *puiHeight) {
  return src_GetSize((IWICBitmapSource *)This, puiWidth, puiHeight);
}
/* Calls src_GetPixelFormat for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_GetPixelFormat(IWICBitmapFrameDecode *This, WICPixelFormatGUID *pPixelFormat) {
  return src_GetPixelFormat((IWICBitmapSource *)This, pPixelFormat);
}
/* Calls src_GetResolution for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_GetResolution(IWICBitmapFrameDecode *This, double *pDpiX, double *pDpiY) {
  return src_GetResolution((IWICBitmapSource *)This, pDpiX, pDpiY);
}
/* Calls src_CopyPalette for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_CopyPalette(IWICBitmapFrameDecode *This, IWICPalette *pIPalette) {
  return src_CopyPalette((IWICBitmapSource *)This, pIPalette);
}
/* Calls src_CopyPixels for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_CopyPixels(IWICBitmapFrameDecode *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer) {
  return src_CopyPixels((IWICBitmapSource *)This, prc, cbStride, cbBufferSize, pbBuffer);
}
/* Calls fr_GetMetadataQueryReader for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_GetMetadataQueryReader(IWICBitmapFrameDecode *This, IWICMetadataQueryReader **ppIMetadataQueryReader) {
  return fr_GetMetadataQueryReader((IWICBitmapFrameDecode *)This, ppIMetadataQueryReader);
}
/* Calls fr_GetColorContexts for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_GetColorContexts(IWICBitmapFrameDecode *This, UINT cCount, IWICColorContext **ppIColorContexts, UINT *pcActualCount) {
  return fr_GetColorContexts((IWICBitmapFrameDecode *)This, cCount, ppIColorContexts, pcActualCount);
}
/* Calls fr_GetThumbnail for IWICBitmapFrameDecode. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicframe_GetThumbnail(IWICBitmapFrameDecode *This, IWICBitmapSource **ppIThumbnail) {
  return fr_GetThumbnail((IWICBitmapFrameDecode *)This, ppIThumbnail);
}
static const IWICBitmapFrameDecodeVtbl wicframe_vtbl = {
    wicframe_QueryInterface,
    wicframe_AddRef,
    wicframe_Release,
    wicframe_GetSize,
    wicframe_GetPixelFormat,
    wicframe_GetResolution,
    wicframe_CopyPalette,
    wicframe_CopyPixels,
    wicframe_GetMetadataQueryReader,
    wicframe_GetColorContexts,
    wicframe_GetThumbnail,
};

/* Calls src_QueryInterface for IWICFormatConverter. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicconv_QueryInterface(IWICFormatConverter *This, REFIID riid, void **ppvObject) {
  return src_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls src_AddRef for IWICFormatConverter. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicconv_AddRef(IWICFormatConverter *This) {
  return src_AddRef((IUnknown *)This);
}
/* Calls src_Release for IWICFormatConverter. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicconv_Release(IWICFormatConverter *This) {
  return src_Release((IUnknown *)This);
}
/* Calls src_GetSize for IWICFormatConverter. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicconv_GetSize(IWICFormatConverter *This, UINT *puiWidth, UINT *puiHeight) {
  return src_GetSize((IWICBitmapSource *)This, puiWidth, puiHeight);
}
/* Calls src_GetPixelFormat for IWICFormatConverter. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicconv_GetPixelFormat(IWICFormatConverter *This, WICPixelFormatGUID *pPixelFormat) {
  return src_GetPixelFormat((IWICBitmapSource *)This, pPixelFormat);
}
/* Calls src_GetResolution for IWICFormatConverter. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicconv_GetResolution(IWICFormatConverter *This, double *pDpiX, double *pDpiY) {
  return src_GetResolution((IWICBitmapSource *)This, pDpiX, pDpiY);
}
/* Calls src_CopyPalette for IWICFormatConverter. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicconv_CopyPalette(IWICFormatConverter *This, IWICPalette *pIPalette) {
  return src_CopyPalette((IWICBitmapSource *)This, pIPalette);
}
/* Calls src_CopyPixels for IWICFormatConverter. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicconv_CopyPixels(IWICFormatConverter *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer) {
  return src_CopyPixels((IWICBitmapSource *)This, prc, cbStride, cbBufferSize, pbBuffer);
}
/* Calls cv_Initialize for IWICFormatConverter. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicconv_Initialize(IWICFormatConverter *This, IWICBitmapSource *pISource, REFWICPixelFormatGUID dstFormat, WICBitmapDitherType dither, IWICPalette *pIPalette, double alphaThresholdPercent, WICBitmapPaletteType paletteTranslate) {
  return cv_Initialize((IWICFormatConverter *)This, pISource, dstFormat, dither, pIPalette, alphaThresholdPercent, paletteTranslate);
}
/* Calls cv_CanConvert for IWICFormatConverter. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicconv_CanConvert(IWICFormatConverter *This, REFWICPixelFormatGUID srcPixelFormat, REFWICPixelFormatGUID dstPixelFormat, BOOL *pfCanConvert) {
  return cv_CanConvert((IWICFormatConverter *)This, srcPixelFormat, dstPixelFormat, pfCanConvert);
}
static const IWICFormatConverterVtbl wicconv_vtbl = {
    wicconv_QueryInterface,
    wicconv_AddRef,
    wicconv_Release,
    wicconv_GetSize,
    wicconv_GetPixelFormat,
    wicconv_GetResolution,
    wicconv_CopyPalette,
    wicconv_CopyPixels,
    wicconv_Initialize,
    wicconv_CanConvert,
};

/* Calls src_QueryInterface for IWICBitmapScaler. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicscaler_QueryInterface(IWICBitmapScaler *This, REFIID riid, void **ppvObject) {
  return src_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls src_AddRef for IWICBitmapScaler. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicscaler_AddRef(IWICBitmapScaler *This) {
  return src_AddRef((IUnknown *)This);
}
/* Calls src_Release for IWICBitmapScaler. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicscaler_Release(IWICBitmapScaler *This) {
  return src_Release((IUnknown *)This);
}
/* Calls src_GetSize for IWICBitmapScaler. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicscaler_GetSize(IWICBitmapScaler *This, UINT *puiWidth, UINT *puiHeight) {
  return src_GetSize((IWICBitmapSource *)This, puiWidth, puiHeight);
}
/* Calls src_GetPixelFormat for IWICBitmapScaler. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicscaler_GetPixelFormat(IWICBitmapScaler *This, WICPixelFormatGUID *pPixelFormat) {
  return src_GetPixelFormat((IWICBitmapSource *)This, pPixelFormat);
}
/* Calls src_GetResolution for IWICBitmapScaler. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicscaler_GetResolution(IWICBitmapScaler *This, double *pDpiX, double *pDpiY) {
  return src_GetResolution((IWICBitmapSource *)This, pDpiX, pDpiY);
}
/* Calls src_CopyPalette for IWICBitmapScaler. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicscaler_CopyPalette(IWICBitmapScaler *This, IWICPalette *pIPalette) {
  return src_CopyPalette((IWICBitmapSource *)This, pIPalette);
}
/* Calls src_CopyPixels for IWICBitmapScaler. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicscaler_CopyPixels(IWICBitmapScaler *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer) {
  return src_CopyPixels((IWICBitmapSource *)This, prc, cbStride, cbBufferSize, pbBuffer);
}
/* Calls sc_Initialize for IWICBitmapScaler. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicscaler_Initialize(IWICBitmapScaler *This, IWICBitmapSource *pISource, UINT uiWidth, UINT uiHeight, WICBitmapInterpolationMode mode) {
  return sc_Initialize((IWICBitmapScaler *)This, pISource, uiWidth, uiHeight, mode);
}
static const IWICBitmapScalerVtbl wicscaler_vtbl = {
    wicscaler_QueryInterface,
    wicscaler_AddRef,
    wicscaler_Release,
    wicscaler_GetSize,
    wicscaler_GetPixelFormat,
    wicscaler_GetResolution,
    wicscaler_CopyPalette,
    wicscaler_CopyPixels,
    wicscaler_Initialize,
};

/* Calls src_QueryInterface for IWICBitmapClipper. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicclipper_QueryInterface(IWICBitmapClipper *This, REFIID riid, void **ppvObject) {
  return src_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls src_AddRef for IWICBitmapClipper. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicclipper_AddRef(IWICBitmapClipper *This) {
  return src_AddRef((IUnknown *)This);
}
/* Calls src_Release for IWICBitmapClipper. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicclipper_Release(IWICBitmapClipper *This) {
  return src_Release((IUnknown *)This);
}
/* Calls src_GetSize for IWICBitmapClipper. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicclipper_GetSize(IWICBitmapClipper *This, UINT *puiWidth, UINT *puiHeight) {
  return src_GetSize((IWICBitmapSource *)This, puiWidth, puiHeight);
}
/* Calls src_GetPixelFormat for IWICBitmapClipper. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicclipper_GetPixelFormat(IWICBitmapClipper *This, WICPixelFormatGUID *pPixelFormat) {
  return src_GetPixelFormat((IWICBitmapSource *)This, pPixelFormat);
}
/* Calls src_GetResolution for IWICBitmapClipper. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicclipper_GetResolution(IWICBitmapClipper *This, double *pDpiX, double *pDpiY) {
  return src_GetResolution((IWICBitmapSource *)This, pDpiX, pDpiY);
}
/* Calls src_CopyPalette for IWICBitmapClipper. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicclipper_CopyPalette(IWICBitmapClipper *This, IWICPalette *pIPalette) {
  return src_CopyPalette((IWICBitmapSource *)This, pIPalette);
}
/* Calls src_CopyPixels for IWICBitmapClipper. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicclipper_CopyPixels(IWICBitmapClipper *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer) {
  return src_CopyPixels((IWICBitmapSource *)This, prc, cbStride, cbBufferSize, pbBuffer);
}
/* Calls cl_Initialize for IWICBitmapClipper. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicclipper_Initialize(IWICBitmapClipper *This, IWICBitmapSource *pISource, const WICRect *prc) {
  return cl_Initialize((IWICBitmapClipper *)This, pISource, prc);
}
static const IWICBitmapClipperVtbl wicclipper_vtbl = {
    wicclipper_QueryInterface,
    wicclipper_AddRef,
    wicclipper_Release,
    wicclipper_GetSize,
    wicclipper_GetPixelFormat,
    wicclipper_GetResolution,
    wicclipper_CopyPalette,
    wicclipper_CopyPixels,
    wicclipper_Initialize,
};

/* Calls src_QueryInterface for IWICBitmapFlipRotator. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicflip_QueryInterface(IWICBitmapFlipRotator *This, REFIID riid, void **ppvObject) {
  return src_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls src_AddRef for IWICBitmapFlipRotator. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicflip_AddRef(IWICBitmapFlipRotator *This) {
  return src_AddRef((IUnknown *)This);
}
/* Calls src_Release for IWICBitmapFlipRotator. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicflip_Release(IWICBitmapFlipRotator *This) {
  return src_Release((IUnknown *)This);
}
/* Calls src_GetSize for IWICBitmapFlipRotator. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicflip_GetSize(IWICBitmapFlipRotator *This, UINT *puiWidth, UINT *puiHeight) {
  return src_GetSize((IWICBitmapSource *)This, puiWidth, puiHeight);
}
/* Calls src_GetPixelFormat for IWICBitmapFlipRotator. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicflip_GetPixelFormat(IWICBitmapFlipRotator *This, WICPixelFormatGUID *pPixelFormat) {
  return src_GetPixelFormat((IWICBitmapSource *)This, pPixelFormat);
}
/* Calls src_GetResolution for IWICBitmapFlipRotator. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicflip_GetResolution(IWICBitmapFlipRotator *This, double *pDpiX, double *pDpiY) {
  return src_GetResolution((IWICBitmapSource *)This, pDpiX, pDpiY);
}
/* Calls src_CopyPalette for IWICBitmapFlipRotator. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicflip_CopyPalette(IWICBitmapFlipRotator *This, IWICPalette *pIPalette) {
  return src_CopyPalette((IWICBitmapSource *)This, pIPalette);
}
/* Calls src_CopyPixels for IWICBitmapFlipRotator. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicflip_CopyPixels(IWICBitmapFlipRotator *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer) {
  return src_CopyPixels((IWICBitmapSource *)This, prc, cbStride, cbBufferSize, pbBuffer);
}
/* Calls fl_Initialize for IWICBitmapFlipRotator. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicflip_Initialize(IWICBitmapFlipRotator *This, IWICBitmapSource *pISource, WICBitmapTransformOptions options) {
  return fl_Initialize((IWICBitmapFlipRotator *)This, pISource, options);
}
static const IWICBitmapFlipRotatorVtbl wicflip_vtbl = {
    wicflip_QueryInterface,
    wicflip_AddRef,
    wicflip_Release,
    wicflip_GetSize,
    wicflip_GetPixelFormat,
    wicflip_GetResolution,
    wicflip_CopyPalette,
    wicflip_CopyPixels,
    wicflip_Initialize,
};

/* Calls lk_QueryInterface for IWICBitmapLock. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wiclock_QueryInterface(IWICBitmapLock *This, REFIID riid, void **ppvObject) {
  return lk_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls lk_AddRef for IWICBitmapLock. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wiclock_AddRef(IWICBitmapLock *This) {
  return lk_AddRef((IUnknown *)This);
}
/* Calls lk_Release for IWICBitmapLock. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wiclock_Release(IWICBitmapLock *This) {
  return lk_Release((IUnknown *)This);
}
/* Calls lk_GetSize for IWICBitmapLock. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wiclock_GetSize(IWICBitmapLock *This, UINT *puiWidth, UINT *puiHeight) {
  return lk_GetSize((IWICBitmapLock *)This, puiWidth, puiHeight);
}
/* Calls lk_GetStride for IWICBitmapLock. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wiclock_GetStride(IWICBitmapLock *This, UINT *pcbStride) {
  return lk_GetStride((IWICBitmapLock *)This, pcbStride);
}
/* Calls lk_GetDataPointer for IWICBitmapLock. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wiclock_GetDataPointer(IWICBitmapLock *This, UINT *pcbBufferSize, WICInProcPointer *ppbData) {
  return lk_GetDataPointer((IWICBitmapLock *)This, pcbBufferSize, ppbData);
}
/* Calls lk_GetPixelFormat for IWICBitmapLock. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wiclock_GetPixelFormat(IWICBitmapLock *This, WICPixelFormatGUID *pPixelFormat) {
  return lk_GetPixelFormat((IWICBitmapLock *)This, pPixelFormat);
}
static const IWICBitmapLockVtbl wiclock_vtbl = {
    wiclock_QueryInterface,
    wiclock_AddRef,
    wiclock_Release,
    wiclock_GetSize,
    wiclock_GetStride,
    wiclock_GetDataPointer,
    wiclock_GetPixelFormat,
};
