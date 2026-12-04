/* wic_thunks_decoder.h - the vtables of softgfx WIC objects.
 *
 * This file comes from tools/gen-d2d1.py. Do not change it by hand.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */

/* Calls dec_QueryInterface for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_QueryInterface(IWICBitmapDecoder *This, REFIID riid, void **ppvObject) {
  return dec_QueryInterface((IUnknown *)This, riid, ppvObject);
}
/* Calls dec_AddRef for IWICBitmapDecoder. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicdecoder_AddRef(IWICBitmapDecoder *This) {
  return dec_AddRef((IUnknown *)This);
}
/* Calls dec_Release for IWICBitmapDecoder. */
static D2D_METHOD ULONG STDMETHODCALLTYPE wicdecoder_Release(IWICBitmapDecoder *This) {
  return dec_Release((IUnknown *)This);
}
/* Calls dec_QueryCapability for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_QueryCapability(IWICBitmapDecoder *This, IStream *pIStream, DWORD *pdwCapability) {
  return dec_QueryCapability((IWICBitmapDecoder *)This, pIStream, pdwCapability);
}
/* Calls dec_Initialize for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_Initialize(IWICBitmapDecoder *This, IStream *pIStream, WICDecodeOptions cacheOptions) {
  return dec_Initialize((IWICBitmapDecoder *)This, pIStream, cacheOptions);
}
/* Calls dec_GetContainerFormat for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_GetContainerFormat(IWICBitmapDecoder *This, GUID *pguidContainerFormat) {
  return dec_GetContainerFormat((IWICBitmapDecoder *)This, pguidContainerFormat);
}
/* Calls dec_GetDecoderInfo for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_GetDecoderInfo(IWICBitmapDecoder *This, IWICBitmapDecoderInfo **ppIDecoderInfo) {
  return dec_GetDecoderInfo((IWICBitmapDecoder *)This, ppIDecoderInfo);
}
/* Calls dec_CopyPalette for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_CopyPalette(IWICBitmapDecoder *This, IWICPalette *pIPalette) {
  return dec_CopyPalette((IWICBitmapDecoder *)This, pIPalette);
}
/* Calls dec_GetMetadataQueryReader for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_GetMetadataQueryReader(IWICBitmapDecoder *This, IWICMetadataQueryReader **ppIMetadataQueryReader) {
  return dec_GetMetadataQueryReader((IWICBitmapDecoder *)This, ppIMetadataQueryReader);
}
/* Calls dec_GetPreview for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_GetPreview(IWICBitmapDecoder *This, IWICBitmapSource **ppIBitmapSource) {
  return dec_GetPreview((IWICBitmapDecoder *)This, ppIBitmapSource);
}
/* Calls dec_GetColorContexts for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_GetColorContexts(IWICBitmapDecoder *This, UINT cCount, IWICColorContext **ppIColorContexts, UINT *pcActualCount) {
  return dec_GetColorContexts((IWICBitmapDecoder *)This, cCount, ppIColorContexts, pcActualCount);
}
/* Calls dec_GetThumbnail for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_GetThumbnail(IWICBitmapDecoder *This, IWICBitmapSource **ppIThumbnail) {
  return dec_GetThumbnail((IWICBitmapDecoder *)This, ppIThumbnail);
}
/* Calls dec_GetFrameCount for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_GetFrameCount(IWICBitmapDecoder *This, UINT *pCount) {
  return dec_GetFrameCount((IWICBitmapDecoder *)This, pCount);
}
/* Calls dec_GetFrame for IWICBitmapDecoder. */
static D2D_METHOD HRESULT STDMETHODCALLTYPE wicdecoder_GetFrame(IWICBitmapDecoder *This, UINT index, IWICBitmapFrameDecode **ppIBitmapFrame) {
  return dec_GetFrame((IWICBitmapDecoder *)This, index, ppIBitmapFrame);
}
static const IWICBitmapDecoderVtbl wicdecoder_vtbl = {
    wicdecoder_QueryInterface,
    wicdecoder_AddRef,
    wicdecoder_Release,
    wicdecoder_QueryCapability,
    wicdecoder_Initialize,
    wicdecoder_GetContainerFormat,
    wicdecoder_GetDecoderInfo,
    wicdecoder_CopyPalette,
    wicdecoder_GetMetadataQueryReader,
    wicdecoder_GetPreview,
    wicdecoder_GetColorContexts,
    wicdecoder_GetThumbnail,
    wicdecoder_GetFrameCount,
    wicdecoder_GetFrame,
};
