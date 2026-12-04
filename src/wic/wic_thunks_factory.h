/* wic_thunks_factory.h - the vtables of softgfx WIC objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls pal_QueryInterface for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_QueryInterface(IWICPalette *This, REFIID riid, void **ppvObject) {
  return pal_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls pal_AddRef for IWICPalette. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicpalette_AddRef(IWICPalette *This) {
  return pal_AddRef((IUnknown *)This);
}
/* Calls pal_Release for IWICPalette. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicpalette_Release(IWICPalette *This) {
  return pal_Release((IUnknown *)This);
}
/* Calls pal_InitializePredefined for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_InitializePredefined(IWICPalette *This, WICBitmapPaletteType ePaletteType, BOOL fAddTransparentColor) {
  return pal_InitializePredefined((IWICPalette *)This, ePaletteType, fAddTransparentColor);
}
/* Calls pal_InitializeCustom for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_InitializeCustom(IWICPalette *This, WICColor *pColors, UINT cCount) {
  return pal_InitializeCustom((IWICPalette *)This, pColors, cCount);
}
/* Calls pal_InitializeFromBitmap for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_InitializeFromBitmap(IWICPalette *This, IWICBitmapSource *pISurface, UINT cCount, BOOL fAddTransparentColor) {
  return pal_InitializeFromBitmap((IWICPalette *)This, pISurface, cCount, fAddTransparentColor);
}
/* Calls pal_InitializeFromPalette for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_InitializeFromPalette(IWICPalette *This, IWICPalette *pIPalette) {
  return pal_InitializeFromPalette((IWICPalette *)This, pIPalette);
}
/* Calls pal_GetType for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_GetType(IWICPalette *This, WICBitmapPaletteType *pePaletteType) {
  return pal_GetType((IWICPalette *)This, pePaletteType);
}
/* Calls pal_GetColorCount for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_GetColorCount(IWICPalette *This, UINT *pcCount) {
  return pal_GetColorCount((IWICPalette *)This, pcCount);
}
/* Calls pal_GetColors for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_GetColors(IWICPalette *This, UINT cCount, WICColor *pColors, UINT *pcActualColors) {
  return pal_GetColors((IWICPalette *)This, cCount, pColors, pcActualColors);
}
/* Calls pal_IsBlackWhite for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_IsBlackWhite(IWICPalette *This, BOOL *pfIsBlackWhite) {
  return pal_IsBlackWhite((IWICPalette *)This, pfIsBlackWhite);
}
/* Calls pal_IsGrayscale for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_IsGrayscale(IWICPalette *This, BOOL *pfIsGrayscale) {
  return pal_IsGrayscale((IWICPalette *)This, pfIsGrayscale);
}
/* Calls pal_HasAlpha for IWICPalette. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicpalette_HasAlpha(IWICPalette *This, BOOL *pfHasAlpha) {
  return pal_HasAlpha((IWICPalette *)This, pfHasAlpha);
}
static const IWICPaletteVtbl wicpalette_vtbl = {
    wicpalette_QueryInterface,
    wicpalette_AddRef,
    wicpalette_Release,
    wicpalette_InitializePredefined,
    wicpalette_InitializeCustom,
    wicpalette_InitializeFromBitmap,
    wicpalette_InitializeFromPalette,
    wicpalette_GetType,
    wicpalette_GetColorCount,
    wicpalette_GetColors,
    wicpalette_IsBlackWhite,
    wicpalette_IsGrayscale,
    wicpalette_HasAlpha,
};

/* Calls st_QueryInterface for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_QueryInterface(IWICStream *This, REFIID riid, void **ppvObject) {
  return st_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls st_AddRef for IWICStream. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicstream_AddRef(IWICStream *This) {
  return st_AddRef((IUnknown *)This);
}
/* Calls st_Release for IWICStream. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicstream_Release(IWICStream *This) {
  return st_Release((IUnknown *)This);
}
/* Calls st_Read for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_Read(IWICStream *This, void *pv, ULONG cb, ULONG *pcbRead) {
  return st_Read((ISequentialStream *)This, pv, cb, pcbRead);
}
/* Calls st_Write for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_Write(IWICStream *This, const void *pv, ULONG cb, ULONG *pcbWritten) {
  return st_Write((ISequentialStream *)This, pv, cb, pcbWritten);
}
/* Calls st_Seek for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_Seek(IWICStream *This, LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER *plibNewPosition) {
  return st_Seek((IStream *)This, dlibMove, dwOrigin, plibNewPosition);
}
/* Calls st_SetSize for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_SetSize(IWICStream *This, ULARGE_INTEGER libNewSize) {
  return st_SetSize((IStream *)This, libNewSize);
}
/* Calls st_CopyTo for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_CopyTo(IWICStream *This, IStream *pstm, ULARGE_INTEGER cb, ULARGE_INTEGER *pcbRead, ULARGE_INTEGER *pcbWritten) {
  return st_CopyTo((IStream *)This, pstm, cb, pcbRead, pcbWritten);
}
/* Calls st_Commit for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_Commit(IWICStream *This, DWORD grfCommitFlags) {
  return st_Commit((IStream *)This, grfCommitFlags);
}
/* Calls st_Revert for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_Revert(IWICStream *This) {
  return st_Revert((IStream *)This);
}
/* Calls st_LockRegion for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_LockRegion(IWICStream *This, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType) {
  return st_LockRegion((IStream *)This, libOffset, cb, dwLockType);
}
/* Calls st_UnlockRegion for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_UnlockRegion(IWICStream *This, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType) {
  return st_UnlockRegion((IStream *)This, libOffset, cb, dwLockType);
}
/* Calls st_Stat for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_Stat(IWICStream *This, STATSTG *pstatstg, DWORD grfStatFlag) {
  return st_Stat((IStream *)This, pstatstg, grfStatFlag);
}
/* Calls st_Clone for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_Clone(IWICStream *This, IStream **ppstm) {
  return st_Clone((IStream *)This, ppstm);
}
/* Calls st_InitializeFromIStream for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_InitializeFromIStream(IWICStream *This, IStream *pIStream) {
  return st_InitializeFromIStream((IWICStream *)This, pIStream);
}
/* Calls st_InitializeFromFilename for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_InitializeFromFilename(IWICStream *This, LPCWSTR wzFileName, DWORD dwDesiredAccess) {
  return st_InitializeFromFilename((IWICStream *)This, wzFileName, dwDesiredAccess);
}
/* Calls st_InitializeFromMemory for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_InitializeFromMemory(IWICStream *This, WICInProcPointer pbBuffer, DWORD cbBufferSize) {
  return st_InitializeFromMemory((IWICStream *)This, pbBuffer, cbBufferSize);
}
/* Calls st_InitializeFromIStreamRegion for IWICStream. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicstream_InitializeFromIStreamRegion(IWICStream *This, IStream *pIStream, ULARGE_INTEGER ulOffset, ULARGE_INTEGER ulMaxSize) {
  return st_InitializeFromIStreamRegion((IWICStream *)This, pIStream, ulOffset, ulMaxSize);
}
static const IWICStreamVtbl wicstream_vtbl = {
    wicstream_QueryInterface,
    wicstream_AddRef,
    wicstream_Release,
    wicstream_Read,
    wicstream_Write,
    wicstream_Seek,
    wicstream_SetSize,
    wicstream_CopyTo,
    wicstream_Commit,
    wicstream_Revert,
    wicstream_LockRegion,
    wicstream_UnlockRegion,
    wicstream_Stat,
    wicstream_Clone,
    wicstream_InitializeFromIStream,
    wicstream_InitializeFromFilename,
    wicstream_InitializeFromMemory,
    wicstream_InitializeFromIStreamRegion,
};

/* Calls wf_QueryInterface for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_QueryInterface(IWICImagingFactory *This, REFIID riid, void **ppvObject) {
  return wf_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls wf_AddRef for IWICImagingFactory. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicfactory_AddRef(IWICImagingFactory *This) {
  return wf_AddRef((IUnknown *)This);
}
/* Calls wf_Release for IWICImagingFactory. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicfactory_Release(IWICImagingFactory *This) {
  return wf_Release((IUnknown *)This);
}
/* Calls wf_CreateDecoderFromFilename for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateDecoderFromFilename(IWICImagingFactory *This, LPCWSTR wzFilename, const GUID *pguidVendor, DWORD dwDesiredAccess, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder) {
  return wf_CreateDecoderFromFilename((IWICImagingFactory *)This, wzFilename, pguidVendor, dwDesiredAccess, metadataOptions, ppIDecoder);
}
/* Calls wf_CreateDecoderFromStream for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateDecoderFromStream(IWICImagingFactory *This, IStream *pIStream, const GUID *pguidVendor, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder) {
  return wf_CreateDecoderFromStream((IWICImagingFactory *)This, pIStream, pguidVendor, metadataOptions, ppIDecoder);
}
/* Calls wf_CreateDecoderFromFileHandle for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateDecoderFromFileHandle(IWICImagingFactory *This, ULONG_PTR hFile, const GUID *pguidVendor, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder) {
  return wf_CreateDecoderFromFileHandle((IWICImagingFactory *)This, hFile, pguidVendor, metadataOptions, ppIDecoder);
}
/* Calls wf_CreateComponentInfo for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateComponentInfo(IWICImagingFactory *This, REFCLSID clsidComponent, IWICComponentInfo **ppIInfo) {
  return wf_CreateComponentInfo((IWICImagingFactory *)This, clsidComponent, ppIInfo);
}
/* Calls wf_CreateDecoder for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateDecoder(IWICImagingFactory *This, REFGUID guidContainerFormat, const GUID *pguidVendor, IWICBitmapDecoder **ppIDecoder) {
  return wf_CreateDecoder((IWICImagingFactory *)This, guidContainerFormat, pguidVendor, ppIDecoder);
}
/* Calls wf_CreateEncoder for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateEncoder(IWICImagingFactory *This, REFGUID guidContainerFormat, const GUID *pguidVendor, IWICBitmapEncoder **ppIEncoder) {
  return wf_CreateEncoder((IWICImagingFactory *)This, guidContainerFormat, pguidVendor, ppIEncoder);
}
/* Calls wf_CreatePalette for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreatePalette(IWICImagingFactory *This, IWICPalette **ppIPalette) {
  return wf_CreatePalette((IWICImagingFactory *)This, ppIPalette);
}
/* Calls wf_CreateFormatConverter for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateFormatConverter(IWICImagingFactory *This, IWICFormatConverter **ppIFormatConverter) {
  return wf_CreateFormatConverter((IWICImagingFactory *)This, ppIFormatConverter);
}
/* Calls wf_CreateBitmapScaler for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmapScaler(IWICImagingFactory *This, IWICBitmapScaler **ppIBitmapScaler) {
  return wf_CreateBitmapScaler((IWICImagingFactory *)This, ppIBitmapScaler);
}
/* Calls wf_CreateBitmapClipper for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmapClipper(IWICImagingFactory *This, IWICBitmapClipper **ppIBitmapClipper) {
  return wf_CreateBitmapClipper((IWICImagingFactory *)This, ppIBitmapClipper);
}
/* Calls wf_CreateBitmapFlipRotator for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmapFlipRotator(IWICImagingFactory *This, IWICBitmapFlipRotator **ppIBitmapFlipRotator) {
  return wf_CreateBitmapFlipRotator((IWICImagingFactory *)This, ppIBitmapFlipRotator);
}
/* Calls wf_CreateStream for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateStream(IWICImagingFactory *This, IWICStream **ppIWICStream) {
  return wf_CreateStream((IWICImagingFactory *)This, ppIWICStream);
}
/* Calls wf_CreateColorContext for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateColorContext(IWICImagingFactory *This, IWICColorContext **ppIWICColorContext) {
  return wf_CreateColorContext((IWICImagingFactory *)This, ppIWICColorContext);
}
/* Calls wf_CreateColorTransformer for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateColorTransformer(IWICImagingFactory *This, IWICColorTransform **ppIWICColorTransform) {
  return wf_CreateColorTransformer((IWICImagingFactory *)This, ppIWICColorTransform);
}
/* Calls wf_CreateBitmap for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmap(IWICImagingFactory *This, UINT uiWidth, UINT uiHeight, REFWICPixelFormatGUID pixelFormat, WICBitmapCreateCacheOption option, IWICBitmap **ppIBitmap) {
  return wf_CreateBitmap((IWICImagingFactory *)This, uiWidth, uiHeight, pixelFormat, option, ppIBitmap);
}
/* Calls wf_CreateBitmapFromSource for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmapFromSource(IWICImagingFactory *This, IWICBitmapSource *pIBitmapSource, WICBitmapCreateCacheOption option, IWICBitmap **ppIBitmap) {
  return wf_CreateBitmapFromSource((IWICImagingFactory *)This, pIBitmapSource, option, ppIBitmap);
}
/* Calls wf_CreateBitmapFromSourceRect for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmapFromSourceRect(IWICImagingFactory *This, IWICBitmapSource *pIBitmapSource, UINT x, UINT y, UINT width, UINT height, IWICBitmap **ppIBitmap) {
  return wf_CreateBitmapFromSourceRect((IWICImagingFactory *)This, pIBitmapSource, x, y, width, height, ppIBitmap);
}
/* Calls wf_CreateBitmapFromMemory for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmapFromMemory(IWICImagingFactory *This, UINT uiWidth, UINT uiHeight, REFWICPixelFormatGUID pixelFormat, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer, IWICBitmap **ppIBitmap) {
  return wf_CreateBitmapFromMemory((IWICImagingFactory *)This, uiWidth, uiHeight, pixelFormat, cbStride, cbBufferSize, pbBuffer, ppIBitmap);
}
/* Calls wf_CreateBitmapFromHBITMAP for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmapFromHBITMAP(IWICImagingFactory *This, HBITMAP hBitmap, HPALETTE hPalette, WICBitmapAlphaChannelOption options, IWICBitmap **ppIBitmap) {
  return wf_CreateBitmapFromHBITMAP((IWICImagingFactory *)This, hBitmap, hPalette, options, ppIBitmap);
}
/* Calls wf_CreateBitmapFromHICON for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateBitmapFromHICON(IWICImagingFactory *This, HICON hIcon, IWICBitmap **ppIBitmap) {
  return wf_CreateBitmapFromHICON((IWICImagingFactory *)This, hIcon, ppIBitmap);
}
/* Calls wf_CreateComponentEnumerator for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateComponentEnumerator(IWICImagingFactory *This, DWORD componentTypes, DWORD options, IEnumUnknown **ppIEnumUnknown) {
  return wf_CreateComponentEnumerator((IWICImagingFactory *)This, componentTypes, options, ppIEnumUnknown);
}
/* Calls wf_CreateFastMetadataEncoderFromDecoder for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateFastMetadataEncoderFromDecoder(IWICImagingFactory *This, IWICBitmapDecoder *pIDecoder, IWICFastMetadataEncoder **ppIFastEncoder) {
  return wf_CreateFastMetadataEncoderFromDecoder((IWICImagingFactory *)This, pIDecoder, ppIFastEncoder);
}
/* Calls wf_CreateFastMetadataEncoderFromFrameDecode for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateFastMetadataEncoderFromFrameDecode(IWICImagingFactory *This, IWICBitmapFrameDecode *pIFrameDecoder, IWICFastMetadataEncoder **ppIFastEncoder) {
  return wf_CreateFastMetadataEncoderFromFrameDecode((IWICImagingFactory *)This, pIFrameDecoder, ppIFastEncoder);
}
/* Calls wf_CreateQueryWriter for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateQueryWriter(IWICImagingFactory *This, REFGUID guidMetadataFormat, const GUID *pguidVendor, IWICMetadataQueryWriter **ppIQueryWriter) {
  return wf_CreateQueryWriter((IWICImagingFactory *)This, guidMetadataFormat, pguidVendor, ppIQueryWriter);
}
/* Calls wf_CreateQueryWriterFromReader for IWICImagingFactory. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicfactory_CreateQueryWriterFromReader(IWICImagingFactory *This, IWICMetadataQueryReader *pIQueryReader, const GUID *pguidVendor, IWICMetadataQueryWriter **ppIQueryWriter) {
  return wf_CreateQueryWriterFromReader((IWICImagingFactory *)This, pIQueryReader, pguidVendor, ppIQueryWriter);
}
static const IWICImagingFactoryVtbl wicfactory_vtbl = {
    wicfactory_QueryInterface,
    wicfactory_AddRef,
    wicfactory_Release,
    wicfactory_CreateDecoderFromFilename,
    wicfactory_CreateDecoderFromStream,
    wicfactory_CreateDecoderFromFileHandle,
    wicfactory_CreateComponentInfo,
    wicfactory_CreateDecoder,
    wicfactory_CreateEncoder,
    wicfactory_CreatePalette,
    wicfactory_CreateFormatConverter,
    wicfactory_CreateBitmapScaler,
    wicfactory_CreateBitmapClipper,
    wicfactory_CreateBitmapFlipRotator,
    wicfactory_CreateStream,
    wicfactory_CreateColorContext,
    wicfactory_CreateColorTransformer,
    wicfactory_CreateBitmap,
    wicfactory_CreateBitmapFromSource,
    wicfactory_CreateBitmapFromSourceRect,
    wicfactory_CreateBitmapFromMemory,
    wicfactory_CreateBitmapFromHBITMAP,
    wicfactory_CreateBitmapFromHICON,
    wicfactory_CreateComponentEnumerator,
    wicfactory_CreateFastMetadataEncoderFromDecoder,
    wicfactory_CreateFastMetadataEncoderFromFrameDecode,
    wicfactory_CreateQueryWriter,
    wicfactory_CreateQueryWriterFromReader,
};
