/* wincodec.h - the Windows Imaging Component (WIC) of Windows XP SP3
 * and Windows Vista.
 *
 * softgfx implements a subset of WIC in software (libsgfx-d2d.a): an
 * imaging factory, bitmaps, palettes, streams, a format converter, a
 * scaler, a clipper, a flip rotator, and decoders for BMP and PNG
 * files. Use it when the system has no WIC (Windows XP before service
 * pack 3, and the systems that are not Windows). The vtables have the
 * order of the Windows interfaces.
 *
 * The interface parts of this file come from tools/gen-d2d1.py. Do not
 * change them by hand: change the script and run it again.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_WINCODEC_H
#define SGFX_WINCODEC_H

#include "dcommon.h"

#ifndef interface
#define interface struct
#endif

#ifdef SGFX_WINDOWS
#include <objbase.h>
#else
/* The COM types that WIC uses and sgfx_win.h does not declare. */
#ifndef SGFX_ULARGE_INTEGER_DEFINED
#define SGFX_ULARGE_INTEGER_DEFINED
/* A 64-bit unsigned value with its two 32-bit parts. */
typedef union _ULARGE_INTEGER {
  struct {
#if defined(__BIG_ENDIAN__) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    DWORD HighPart;
    DWORD LowPart;
#else
    DWORD LowPart;
    DWORD HighPart;
#endif
  } u;
  uint64_t QuadPart;
} ULARGE_INTEGER, *PULARGE_INTEGER;
#endif
#ifndef _FILETIME_
#define _FILETIME_
typedef struct _FILETIME {
  DWORD dwLowDateTime;
  DWORD dwHighDateTime;
} FILETIME;
#endif
#ifndef SGFX_ULONG_PTR_DEFINED
#define SGFX_ULONG_PTR_DEFINED
typedef uintptr_t ULONG_PTR;
#endif
#ifndef SGFX_HICON_DEFINED
#define SGFX_HICON_DEFINED
typedef void *HICON;
#endif
typedef WCHAR OLECHAR;
typedef OLECHAR *LPOLESTR;

/* The description of a stream (IStream::Stat). */
typedef struct tagSTATSTG {
  LPOLESTR pwcsName;
  DWORD type;
  ULARGE_INTEGER cbSize;
  FILETIME mtime;
  FILETIME ctime;
  FILETIME atime;
  DWORD grfMode;
  DWORD grfLocksSupported;
  CLSID clsid;
  DWORD grfStateBits;
  DWORD reserved;
} STATSTG;

#define STREAM_SEEK_SET 0
#define STREAM_SEEK_CUR 1
#define STREAM_SEEK_END 2
#define STGTY_STREAM 2
#define STATFLAG_DEFAULT 0
#define STATFLAG_NONAME 1
#define STGM_READ 0x00000000L
#define STGM_WRITE 0x00000001L
#define STGM_READWRITE 0x00000002L
#ifndef GENERIC_READ
#define GENERIC_READ 0x80000000L
#define GENERIC_WRITE 0x40000000L
#endif
#define STG_E_INVALIDFUNCTION ((HRESULT)0x80030001L)
#define STG_E_FILENOTFOUND ((HRESULT)0x80030002L)
#define STG_E_ACCESSDENIED ((HRESULT)0x80030005L)
#define STG_E_INVALIDPOINTER ((HRESULT)0x80030009L)
#define STG_E_MEDIUMFULL ((HRESULT)0x80030070L)

/* softgfx does not implement these types: WIC uses only pointers to
 * them. */
typedef struct tagPROPVARIANT PROPVARIANT;
#ifndef __IEnumString_FWD_DEFINED__
#define __IEnumString_FWD_DEFINED__
typedef interface IEnumString IEnumString;
#endif
#ifndef __IEnumUnknown_FWD_DEFINED__
#define __IEnumUnknown_FWD_DEFINED__
typedef interface IEnumUnknown IEnumUnknown;
#endif

/* BEGIN GENERATED STREAMS */
/* Forward declarations of the interfaces. */
#ifndef __ISequentialStream_FWD_DEFINED__
#define __ISequentialStream_FWD_DEFINED__
typedef interface ISequentialStream ISequentialStream;
#endif
#ifndef __IStream_FWD_DEFINED__
#define __IStream_FWD_DEFINED__
typedef interface IStream IStream;
#endif

#ifdef __cplusplus
extern "C" {
#endif
DEFINE_GUID(IID_ISequentialStream, 0x0c733a30, 0x2a1c, 0x11ce, 0xad, 0xe5, 0x00, 0xaa, 0x00, 0x44, 0x77, 0x3a);
DEFINE_GUID(IID_IStream, 0x0000000c, 0x0000, 0x0000, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46);
#ifdef __cplusplus
}
#endif

/* ISequentialStream */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface ISequentialStream : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE Read(void *pv, ULONG cb, ULONG *pcbRead) = 0;
  virtual HRESULT STDMETHODCALLTYPE Write(const void *pv, ULONG cb, ULONG *pcbWritten) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(ISequentialStream, 0x0c733a30, 0x2a1c, 0x11ce, 0xad, 0xe5, 0x00, 0xaa, 0x00, 0x44, 0x77, 0x3a)
#endif
#else
typedef struct ISequentialStreamVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(ISequentialStream *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(ISequentialStream *This);
  ULONG (STDMETHODCALLTYPE *Release)(ISequentialStream *This);
  /* ISequentialStream */
  HRESULT (STDMETHODCALLTYPE *Read)(ISequentialStream *This, void *pv, ULONG cb, ULONG *pcbRead);
  HRESULT (STDMETHODCALLTYPE *Write)(ISequentialStream *This, const void *pv, ULONG cb, ULONG *pcbWritten);
} ISequentialStreamVtbl;
interface ISequentialStream {
  const ISequentialStreamVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define ISequentialStream_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define ISequentialStream_AddRef(This) (This)->lpVtbl->AddRef(This)
#define ISequentialStream_Release(This) (This)->lpVtbl->Release(This)
#define ISequentialStream_Read(This, pv, cb, pcbRead) (This)->lpVtbl->Read(This, pv, cb, pcbRead)
#define ISequentialStream_Write(This, pv, cb, pcbWritten) (This)->lpVtbl->Write(This, pv, cb, pcbWritten)
#endif
#endif

/* IStream */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IStream : public ISequentialStream {
  virtual HRESULT STDMETHODCALLTYPE Seek(LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER *plibNewPosition) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetSize(ULARGE_INTEGER libNewSize) = 0;
  virtual HRESULT STDMETHODCALLTYPE CopyTo(IStream *pstm, ULARGE_INTEGER cb, ULARGE_INTEGER *pcbRead, ULARGE_INTEGER *pcbWritten) = 0;
  virtual HRESULT STDMETHODCALLTYPE Commit(DWORD grfCommitFlags) = 0;
  virtual HRESULT STDMETHODCALLTYPE Revert() = 0;
  virtual HRESULT STDMETHODCALLTYPE LockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType) = 0;
  virtual HRESULT STDMETHODCALLTYPE UnlockRegion(ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType) = 0;
  virtual HRESULT STDMETHODCALLTYPE Stat(STATSTG *pstatstg, DWORD grfStatFlag) = 0;
  virtual HRESULT STDMETHODCALLTYPE Clone(IStream **ppstm) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IStream, 0x0000000c, 0x0000, 0x0000, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46)
#endif
#else
typedef struct IStreamVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IStream *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IStream *This);
  ULONG (STDMETHODCALLTYPE *Release)(IStream *This);
  /* ISequentialStream */
  HRESULT (STDMETHODCALLTYPE *Read)(IStream *This, void *pv, ULONG cb, ULONG *pcbRead);
  HRESULT (STDMETHODCALLTYPE *Write)(IStream *This, const void *pv, ULONG cb, ULONG *pcbWritten);
  /* IStream */
  HRESULT (STDMETHODCALLTYPE *Seek)(IStream *This, LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER *plibNewPosition);
  HRESULT (STDMETHODCALLTYPE *SetSize)(IStream *This, ULARGE_INTEGER libNewSize);
  HRESULT (STDMETHODCALLTYPE *CopyTo)(IStream *This, IStream *pstm, ULARGE_INTEGER cb, ULARGE_INTEGER *pcbRead, ULARGE_INTEGER *pcbWritten);
  HRESULT (STDMETHODCALLTYPE *Commit)(IStream *This, DWORD grfCommitFlags);
  HRESULT (STDMETHODCALLTYPE *Revert)(IStream *This);
  HRESULT (STDMETHODCALLTYPE *LockRegion)(IStream *This, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
  HRESULT (STDMETHODCALLTYPE *UnlockRegion)(IStream *This, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
  HRESULT (STDMETHODCALLTYPE *Stat)(IStream *This, STATSTG *pstatstg, DWORD grfStatFlag);
  HRESULT (STDMETHODCALLTYPE *Clone)(IStream *This, IStream **ppstm);
} IStreamVtbl;
interface IStream {
  const IStreamVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IStream_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IStream_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IStream_Release(This) (This)->lpVtbl->Release(This)
#define IStream_Read(This, pv, cb, pcbRead) (This)->lpVtbl->Read(This, pv, cb, pcbRead)
#define IStream_Write(This, pv, cb, pcbWritten) (This)->lpVtbl->Write(This, pv, cb, pcbWritten)
#define IStream_Seek(This, dlibMove, dwOrigin, plibNewPosition) (This)->lpVtbl->Seek(This, dlibMove, dwOrigin, plibNewPosition)
#define IStream_SetSize(This, libNewSize) (This)->lpVtbl->SetSize(This, libNewSize)
#define IStream_CopyTo(This, pstm, cb, pcbRead, pcbWritten) (This)->lpVtbl->CopyTo(This, pstm, cb, pcbRead, pcbWritten)
#define IStream_Commit(This, grfCommitFlags) (This)->lpVtbl->Commit(This, grfCommitFlags)
#define IStream_Revert(This) (This)->lpVtbl->Revert(This)
#define IStream_LockRegion(This, libOffset, cb, dwLockType) (This)->lpVtbl->LockRegion(This, libOffset, cb, dwLockType)
#define IStream_UnlockRegion(This, libOffset, cb, dwLockType) (This)->lpVtbl->UnlockRegion(This, libOffset, cb, dwLockType)
#define IStream_Stat(This, pstatstg, grfStatFlag) (This)->lpVtbl->Stat(This, pstatstg, grfStatFlag)
#define IStream_Clone(This, ppstm) (This)->lpVtbl->Clone(This, ppstm)
#endif
#endif

/* END GENERATED STREAMS */
#endif /* SGFX_WINDOWS */

/* softgfx does not implement these interfaces: the factory and the
 * decoders give E_NOTIMPL for them. */
#ifndef __IWICComponentInfo_FWD_DEFINED__
#define __IWICComponentInfo_FWD_DEFINED__
typedef interface IWICComponentInfo IWICComponentInfo;
#endif
#ifndef __IWICBitmapDecoderInfo_FWD_DEFINED__
#define __IWICBitmapDecoderInfo_FWD_DEFINED__
typedef interface IWICBitmapDecoderInfo IWICBitmapDecoderInfo;
#endif
#ifndef __IWICBitmapEncoder_FWD_DEFINED__
#define __IWICBitmapEncoder_FWD_DEFINED__
typedef interface IWICBitmapEncoder IWICBitmapEncoder;
#endif

#define WINCODEC_SDK_VERSION 0x0236
#define CODEC_FORCE_DWORD 0x7FFFFFFF

/* A rectangle of pixels. */
typedef struct WICRect {
  INT X;
  INT Y;
  INT Width;
  INT Height;
} WICRect;

/* A color: 0xAARRGGBB. */
typedef UINT32 WICColor;
/* A pointer to memory in the process. */
typedef BYTE *WICInProcPointer;
/* A pixel format. */
typedef GUID WICPixelFormatGUID;
#ifdef __cplusplus
#define REFWICPixelFormatGUID const WICPixelFormatGUID &
#else
#define REFWICPixelFormatGUID const WICPixelFormatGUID *
#endif

/* When a decoder reads the metadata. */
typedef enum WICDecodeOptions {
  WICDecodeMetadataCacheOnDemand = 0x00000000,
  WICDecodeMetadataCacheOnLoad = 0x00000001,
  WICMETADATACACHEOPTION_FORCE_DWORD = CODEC_FORCE_DWORD
} WICDecodeOptions;

/* When a new bitmap reads the pixels of its source. */
typedef enum WICBitmapCreateCacheOption {
  WICBitmapNoCache = 0x00000000,
  WICBitmapCacheOnDemand = 0x00000001,
  WICBitmapCacheOnLoad = 0x00000002,
  WICBITMAPCREATECACHEOPTION_FORCE_DWORD = CODEC_FORCE_DWORD
} WICBitmapCreateCacheOption;

/* The use of the alpha of an HBITMAP. */
typedef enum WICBitmapAlphaChannelOption {
  WICBitmapUseAlpha = 0x00000000,
  WICBitmapUsePremultipliedAlpha = 0x00000001,
  WICBitmapIgnoreAlpha = 0x00000002,
  WICBITMAPALPHACHANNELOPTIONS_FORCE_DWORD = CODEC_FORCE_DWORD
} WICBitmapAlphaChannelOption;

/* What a decoder can do with a stream. */
typedef enum WICBitmapDecoderCapabilities {
  WICBitmapDecoderCapabilitySameEncoder = 0x00000001,
  WICBitmapDecoderCapabilityCanDecodeAllImages = 0x00000002,
  WICBitmapDecoderCapabilityCanDecodeSomeImages = 0x00000004,
  WICBitmapDecoderCapabilityCanEnumerateMetadata = 0x00000008,
  WICBitmapDecoderCapabilityCanDecodeThumbnail = 0x00000010
} WICBitmapDecoderCapabilities;

/* The dither of a format converter. */
typedef enum WICBitmapDitherType {
  WICBitmapDitherTypeNone = 0x00000000,
  WICBitmapDitherTypeSolid = 0x00000000,
  WICBitmapDitherTypeOrdered4x4 = 0x00000001,
  WICBitmapDitherTypeOrdered8x8 = 0x00000002,
  WICBitmapDitherTypeOrdered16x16 = 0x00000003,
  WICBitmapDitherTypeSpiral4x4 = 0x00000004,
  WICBitmapDitherTypeSpiral8x8 = 0x00000005,
  WICBitmapDitherTypeDualSpiral4x4 = 0x00000006,
  WICBitmapDitherTypeDualSpiral8x8 = 0x00000007,
  WICBitmapDitherTypeErrorDiffusion = 0x00000008,
  WICBITMAPDITHERTYPE_FORCE_DWORD = CODEC_FORCE_DWORD
} WICBitmapDitherType;

/* The cache of an encoder. */
typedef enum WICBitmapEncoderCacheOption {
  WICBitmapEncoderCacheInMemory = 0x00000000,
  WICBitmapEncoderCacheTempFile = 0x00000001,
  WICBitmapEncoderNoCache = 0x00000002,
  WICBITMAPENCODERCACHEOPTION_FORCE_DWORD = CODEC_FORCE_DWORD
} WICBitmapEncoderCacheOption;

/* The interpolation of a scaler. */
typedef enum WICBitmapInterpolationMode {
  WICBitmapInterpolationModeNearestNeighbor = 0x00000000,
  WICBitmapInterpolationModeLinear = 0x00000001,
  WICBitmapInterpolationModeCubic = 0x00000002,
  WICBitmapInterpolationModeFant = 0x00000003,
  WICBITMAPINTERPOLATIONMODE_FORCE_DWORD = CODEC_FORCE_DWORD
} WICBitmapInterpolationMode;

/* The access of a bitmap lock. */
typedef enum WICBitmapLockFlags {
  WICBitmapLockRead = 0x00000001,
  WICBitmapLockWrite = 0x00000002,
  WICBITMAPLOCKFLAGS_FORCE_DWORD = CODEC_FORCE_DWORD
} WICBitmapLockFlags;

/* The kinds of palettes. */
typedef enum WICBitmapPaletteType {
  WICBitmapPaletteTypeCustom = 0x00000000,
  WICBitmapPaletteTypeMedianCut = 0x00000001,
  WICBitmapPaletteTypeFixedBW = 0x00000002,
  WICBitmapPaletteTypeFixedHalftone8 = 0x00000003,
  WICBitmapPaletteTypeFixedHalftone27 = 0x00000004,
  WICBitmapPaletteTypeFixedHalftone64 = 0x00000005,
  WICBitmapPaletteTypeFixedHalftone125 = 0x00000006,
  WICBitmapPaletteTypeFixedHalftone216 = 0x00000007,
  WICBitmapPaletteTypeFixedWebPalette = WICBitmapPaletteTypeFixedHalftone216,
  WICBitmapPaletteTypeFixedHalftone252 = 0x00000008,
  WICBitmapPaletteTypeFixedHalftone256 = 0x00000009,
  WICBitmapPaletteTypeFixedGray4 = 0x0000000A,
  WICBitmapPaletteTypeFixedGray16 = 0x0000000B,
  WICBitmapPaletteTypeFixedGray256 = 0x0000000C,
  WICBITMAPPALETTETYPE_FORCE_DWORD = CODEC_FORCE_DWORD
} WICBitmapPaletteType;

/* The rotations and flips of a flip rotator. */
typedef enum WICBitmapTransformOptions {
  WICBitmapTransformRotate0 = 0x00000000,
  WICBitmapTransformRotate90 = 0x00000001,
  WICBitmapTransformRotate180 = 0x00000002,
  WICBitmapTransformRotate270 = 0x00000003,
  WICBitmapTransformFlipHorizontal = 0x00000008,
  WICBitmapTransformFlipVertical = 0x00000010,
  WICBITMAPTRANSFORMOPTIONS_FORCE_DWORD = CODEC_FORCE_DWORD
} WICBitmapTransformOptions;

/* The kinds of color contexts. */
typedef enum WICColorContextType {
  WICColorContextUninitialized = 0x00000000,
  WICColorContextProfile = 0x00000001,
  WICColorContextExifColorSpace = 0x00000002
} WICColorContextType;

/* The kinds of components. */
typedef enum WICComponentType {
  WICDecoder = 0x00000001,
  WICEncoder = 0x00000002,
  WICPixelFormatConverter = 0x00000004,
  WICMetadataReader = 0x00000008,
  WICMetadataWriter = 0x00000010,
  WICPixelFormat = 0x00000020,
  WICCOMPONENTTYPE_FORCE_DWORD = CODEC_FORCE_DWORD
} WICComponentType;

/* The WIC error codes. */
#ifndef WINCODEC_ERR_WRONGSTATE
#define WINCODEC_ERR_WRONGSTATE ((HRESULT)0x88982F04L)
#define WINCODEC_ERR_VALUEOUTOFRANGE ((HRESULT)0x88982F05L)
#define WINCODEC_ERR_UNKNOWNIMAGEFORMAT ((HRESULT)0x88982F07L)
#define WINCODEC_ERR_UNSUPPORTEDVERSION ((HRESULT)0x88982F0BL)
#define WINCODEC_ERR_NOTINITIALIZED ((HRESULT)0x88982F0CL)
#define WINCODEC_ERR_ALREADYLOCKED ((HRESULT)0x88982F0DL)
#define WINCODEC_ERR_PROPERTYNOTFOUND ((HRESULT)0x88982F40L)
#define WINCODEC_ERR_CODECPRESENT ((HRESULT)0x88982F43L)
#define WINCODEC_ERR_CODECNOTHUMBNAIL ((HRESULT)0x88982F44L)
#define WINCODEC_ERR_PALETTEUNAVAILABLE ((HRESULT)0x88982F45L)
#define WINCODEC_ERR_CODECTOOMANYSCANLINES ((HRESULT)0x88982F46L)
#define WINCODEC_ERR_INTERNALERROR ((HRESULT)0x88982F48L)
#define WINCODEC_ERR_SOURCERECTDOESNOTMATCHDIMENSIONS ((HRESULT)0x88982F49L)
#define WINCODEC_ERR_COMPONENTNOTFOUND ((HRESULT)0x88982F50L)
#define WINCODEC_ERR_IMAGESIZEOUTOFRANGE ((HRESULT)0x88982F51L)
#define WINCODEC_ERR_BADIMAGE ((HRESULT)0x88982F60L)
#define WINCODEC_ERR_BADHEADER ((HRESULT)0x88982F61L)
#define WINCODEC_ERR_FRAMEMISSING ((HRESULT)0x88982F62L)
#define WINCODEC_ERR_BADMETADATAHEADER ((HRESULT)0x88982F63L)
#define WINCODEC_ERR_BADSTREAMDATA ((HRESULT)0x88982F70L)
#define WINCODEC_ERR_STREAMWRITE ((HRESULT)0x88982F71L)
#define WINCODEC_ERR_STREAMREAD ((HRESULT)0x88982F72L)
#define WINCODEC_ERR_STREAMNOTAVAILABLE ((HRESULT)0x88982F73L)
#define WINCODEC_ERR_UNSUPPORTEDPIXELFORMAT ((HRESULT)0x88982F80L)
#define WINCODEC_ERR_UNSUPPORTEDOPERATION ((HRESULT)0x88982F81L)
#define WINCODEC_ERR_INSUFFICIENTBUFFER ((HRESULT)0x88982F8CL)
#define WINCODEC_ERR_UNEXPECTEDSIZE ((HRESULT)0x88982F8FL)
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* The classes and the container formats. */
DEFINE_GUID(CLSID_WICImagingFactory, 0xcacaf262, 0x9370, 0x4615, 0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a);
DEFINE_GUID(CLSID_WICBmpDecoder, 0x6b462062, 0x7cbf, 0x400d, 0x9f, 0xdb, 0x81, 0x3d, 0xd1, 0x0f, 0x27, 0x78);
DEFINE_GUID(CLSID_WICPngDecoder, 0x389ea17b, 0x5078, 0x4cde, 0xb6, 0xef, 0x25, 0xc1, 0x51, 0x75, 0xc7, 0x51);
DEFINE_GUID(GUID_VendorMicrosoft, 0xf0e749ca, 0xedef, 0x4589, 0xa7, 0x3a, 0xee, 0x0e, 0x62, 0x6a, 0x2a, 0x2b);
DEFINE_GUID(GUID_ContainerFormatBmp, 0x0af1d87e, 0xfcfe, 0x4188, 0xbd, 0xeb, 0xa7, 0x90, 0x64, 0x71, 0xcb, 0xe3);
DEFINE_GUID(GUID_ContainerFormatPng, 0x1b7cfaf4, 0x713f, 0x473c, 0xbb, 0xcd, 0x61, 0x37, 0x42, 0x5f, 0xae, 0xaf);
DEFINE_GUID(GUID_ContainerFormatIco, 0xa3a860c4, 0x338f, 0x4c17, 0x91, 0x9a, 0xfb, 0xa4, 0xb5, 0x62, 0x8f, 0x21);
DEFINE_GUID(GUID_ContainerFormatJpeg, 0x19e4a5aa, 0x5662, 0x4fc5, 0xa0, 0xc0, 0x17, 0x58, 0x02, 0x8e, 0x10, 0x57);
DEFINE_GUID(GUID_ContainerFormatTiff, 0x163bcc30, 0xe2e9, 0x4f0b, 0x96, 0x1d, 0xa3, 0xe9, 0xfd, 0xb7, 0x88, 0xa3);
DEFINE_GUID(GUID_ContainerFormatGif, 0x1f8a5601, 0x7d4d, 0x4cbd, 0x9c, 0x82, 0x1b, 0xc8, 0xd4, 0xee, 0xb9, 0xa5);
DEFINE_GUID(GUID_ContainerFormatWmp, 0x57a37caa, 0x367a, 0x4540, 0x91, 0x6b, 0xf1, 0x83, 0xc5, 0x09, 0x3a, 0x4b);

/* The pixel formats. */
#define SGFX_WIC_PF(name, last)                                                                    \
  DEFINE_GUID(GUID_WICPixelFormat##name, 0x6fddc324, 0x4e03, 0x4bfe, 0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, last)
SGFX_WIC_PF(DontCare, 0x00);
SGFX_WIC_PF(1bppIndexed, 0x01);
SGFX_WIC_PF(2bppIndexed, 0x02);
SGFX_WIC_PF(4bppIndexed, 0x03);
SGFX_WIC_PF(8bppIndexed, 0x04);
SGFX_WIC_PF(BlackWhite, 0x05);
SGFX_WIC_PF(2bppGray, 0x06);
SGFX_WIC_PF(4bppGray, 0x07);
SGFX_WIC_PF(8bppGray, 0x08);
SGFX_WIC_PF(16bppBGR555, 0x09);
SGFX_WIC_PF(16bppBGR565, 0x0a);
SGFX_WIC_PF(16bppGray, 0x0b);
SGFX_WIC_PF(24bppBGR, 0x0c);
SGFX_WIC_PF(24bppRGB, 0x0d);
SGFX_WIC_PF(32bppBGR, 0x0e);
SGFX_WIC_PF(32bppBGRA, 0x0f);
SGFX_WIC_PF(32bppPBGRA, 0x10);
SGFX_WIC_PF(48bppRGB, 0x15);
SGFX_WIC_PF(64bppRGBA, 0x16);
SGFX_WIC_PF(64bppPRGBA, 0x17);
#undef SGFX_WIC_PF
DEFINE_GUID(GUID_WICPixelFormat8bppAlpha, 0xe6cd0116, 0xeeba, 0x4161, 0xaa, 0x85, 0x27, 0xdd, 0x9f, 0xb3, 0xa8,
            0x95);
DEFINE_GUID(GUID_WICPixelFormat16bppBGRA5551, 0x05ec7c2b, 0xf1e6, 0x4961, 0xad, 0x46, 0xe1, 0xcc, 0x81, 0x0a, 0x87,
            0xd2);
DEFINE_GUID(GUID_WICPixelFormat32bppRGB, 0xd98c6b95, 0x3efe, 0x47d6, 0xbb, 0x25, 0xeb, 0x17, 0x48, 0xab, 0x0c,
            0xf1);
DEFINE_GUID(GUID_WICPixelFormat32bppRGBA, 0xf5c7ad2d, 0x6a8d, 0x43dd, 0xa7, 0xa8, 0xa2, 0x99, 0x35, 0x26, 0x1a,
            0xe9);
DEFINE_GUID(GUID_WICPixelFormat32bppPRGBA, 0x3cc4a650, 0xa527, 0x4d37, 0xa9, 0x16, 0x31, 0x42, 0xc7, 0xeb, 0xed,
            0xba);
DEFINE_GUID(GUID_WICPixelFormat48bppBGR, 0xe605a384, 0xb468, 0x46ce, 0xbb, 0x2e, 0x36, 0xf1, 0x80, 0xe6, 0x43,
            0x13);
DEFINE_GUID(GUID_WICPixelFormat64bppBGRA, 0x1562ff7c, 0xd352, 0x46f9, 0x97, 0x9e, 0x42, 0x97, 0x6b, 0x79, 0x22,
            0x46);
DEFINE_GUID(GUID_WICPixelFormat64bppPBGRA, 0x8c518e8e, 0xa4ec, 0x468b, 0xae, 0x70, 0xc9, 0xa3, 0x5a, 0x9c, 0x55,
            0x30);

#ifdef __cplusplus
}
#endif

/* BEGIN GENERATED INTERFACES */
/* Forward declarations of the interfaces. */
#ifndef __IWICColorContext_FWD_DEFINED__
#define __IWICColorContext_FWD_DEFINED__
typedef interface IWICColorContext IWICColorContext;
#endif
#ifndef __IWICBitmapSource_FWD_DEFINED__
#define __IWICBitmapSource_FWD_DEFINED__
typedef interface IWICBitmapSource IWICBitmapSource;
#endif
#ifndef __IWICBitmapLock_FWD_DEFINED__
#define __IWICBitmapLock_FWD_DEFINED__
typedef interface IWICBitmapLock IWICBitmapLock;
#endif
#ifndef __IWICBitmapFlipRotator_FWD_DEFINED__
#define __IWICBitmapFlipRotator_FWD_DEFINED__
typedef interface IWICBitmapFlipRotator IWICBitmapFlipRotator;
#endif
#ifndef __IWICBitmap_FWD_DEFINED__
#define __IWICBitmap_FWD_DEFINED__
typedef interface IWICBitmap IWICBitmap;
#endif
#ifndef __IWICPalette_FWD_DEFINED__
#define __IWICPalette_FWD_DEFINED__
typedef interface IWICPalette IWICPalette;
#endif
#ifndef __IWICMetadataQueryReader_FWD_DEFINED__
#define __IWICMetadataQueryReader_FWD_DEFINED__
typedef interface IWICMetadataQueryReader IWICMetadataQueryReader;
#endif
#ifndef __IWICMetadataQueryWriter_FWD_DEFINED__
#define __IWICMetadataQueryWriter_FWD_DEFINED__
typedef interface IWICMetadataQueryWriter IWICMetadataQueryWriter;
#endif
#ifndef __IWICBitmapFrameDecode_FWD_DEFINED__
#define __IWICBitmapFrameDecode_FWD_DEFINED__
typedef interface IWICBitmapFrameDecode IWICBitmapFrameDecode;
#endif
#ifndef __IWICBitmapDecoder_FWD_DEFINED__
#define __IWICBitmapDecoder_FWD_DEFINED__
typedef interface IWICBitmapDecoder IWICBitmapDecoder;
#endif
#ifndef __IWICFormatConverter_FWD_DEFINED__
#define __IWICFormatConverter_FWD_DEFINED__
typedef interface IWICFormatConverter IWICFormatConverter;
#endif
#ifndef __IWICStream_FWD_DEFINED__
#define __IWICStream_FWD_DEFINED__
typedef interface IWICStream IWICStream;
#endif
#ifndef __IWICBitmapScaler_FWD_DEFINED__
#define __IWICBitmapScaler_FWD_DEFINED__
typedef interface IWICBitmapScaler IWICBitmapScaler;
#endif
#ifndef __IWICBitmapClipper_FWD_DEFINED__
#define __IWICBitmapClipper_FWD_DEFINED__
typedef interface IWICBitmapClipper IWICBitmapClipper;
#endif
#ifndef __IWICColorTransform_FWD_DEFINED__
#define __IWICColorTransform_FWD_DEFINED__
typedef interface IWICColorTransform IWICColorTransform;
#endif
#ifndef __IWICFastMetadataEncoder_FWD_DEFINED__
#define __IWICFastMetadataEncoder_FWD_DEFINED__
typedef interface IWICFastMetadataEncoder IWICFastMetadataEncoder;
#endif
#ifndef __IWICImagingFactory_FWD_DEFINED__
#define __IWICImagingFactory_FWD_DEFINED__
typedef interface IWICImagingFactory IWICImagingFactory;
#endif

#ifdef __cplusplus
extern "C" {
#endif
DEFINE_GUID(IID_IWICColorContext, 0x3c613a02, 0x34b2, 0x44ea, 0x9a, 0x7c, 0x45, 0xae, 0xa9, 0xc6, 0xfd, 0x6d);
DEFINE_GUID(IID_IWICBitmapSource, 0x00000120, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94);
DEFINE_GUID(IID_IWICBitmapLock, 0x00000123, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94);
DEFINE_GUID(IID_IWICBitmapFlipRotator, 0x5009834f, 0x2d6a, 0x41ce, 0x9e, 0x1b, 0x17, 0xc5, 0xaf, 0xf7, 0xa7, 0x82);
DEFINE_GUID(IID_IWICBitmap, 0x00000121, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94);
DEFINE_GUID(IID_IWICPalette, 0x00000040, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94);
DEFINE_GUID(IID_IWICMetadataQueryReader, 0x30989668, 0xe1c9, 0x4597, 0xb3, 0x95, 0x45, 0x8e, 0xed, 0xb8, 0x08, 0xdf);
DEFINE_GUID(IID_IWICMetadataQueryWriter, 0xa721791a, 0x0def, 0x4d06, 0xbd, 0x91, 0x21, 0x18, 0xbf, 0x1d, 0xb1, 0x0b);
DEFINE_GUID(IID_IWICBitmapFrameDecode, 0x3b16811b, 0x6a43, 0x4ec9, 0xa8, 0x13, 0x3d, 0x93, 0x0c, 0x13, 0xb9, 0x40);
DEFINE_GUID(IID_IWICBitmapDecoder, 0x9edde9e7, 0x8dee, 0x47ea, 0x99, 0xdf, 0xe6, 0xfa, 0xf2, 0xed, 0x44, 0xbf);
DEFINE_GUID(IID_IWICFormatConverter, 0x00000301, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94);
DEFINE_GUID(IID_IWICStream, 0x135ff860, 0x22b7, 0x4ddf, 0xb0, 0xf6, 0x21, 0x8f, 0x4f, 0x29, 0x9a, 0x43);
DEFINE_GUID(IID_IWICBitmapScaler, 0x00000302, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94);
DEFINE_GUID(IID_IWICBitmapClipper, 0xe4fbcf03, 0x223d, 0x4e81, 0x93, 0x33, 0xd6, 0x35, 0x55, 0x6d, 0xd1, 0xb5);
DEFINE_GUID(IID_IWICColorTransform, 0xb66f034f, 0xd0e2, 0x40ab, 0xb4, 0x36, 0x6d, 0xe3, 0x9e, 0x32, 0x1a, 0x94);
DEFINE_GUID(IID_IWICFastMetadataEncoder, 0xb84e2c09, 0x78c9, 0x4ac4, 0x8b, 0xd3, 0x52, 0x4a, 0xe1, 0x66, 0x3a, 0x2f);
DEFINE_GUID(IID_IWICImagingFactory, 0xec5ec8a9, 0xc395, 0x4314, 0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70);
#ifdef __cplusplus
}
#endif

/* IWICColorContext */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICColorContext : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE InitializeFromFilename(LPCWSTR wzFilename) = 0;
  virtual HRESULT STDMETHODCALLTYPE InitializeFromMemory(const BYTE *pbBuffer, UINT cbBufferSize) = 0;
  virtual HRESULT STDMETHODCALLTYPE InitializeFromExifColorSpace(UINT value) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetType(WICColorContextType *pType) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetProfileBytes(UINT cbBuffer, BYTE *pbBuffer, UINT *pcbActual) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetExifColorSpace(UINT *pValue) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICColorContext, 0x3c613a02, 0x34b2, 0x44ea, 0x9a, 0x7c, 0x45, 0xae, 0xa9, 0xc6, 0xfd, 0x6d)
#endif
#else
typedef struct IWICColorContextVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICColorContext *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICColorContext *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICColorContext *This);
  /* IWICColorContext */
  HRESULT (STDMETHODCALLTYPE *InitializeFromFilename)(IWICColorContext *This, LPCWSTR wzFilename);
  HRESULT (STDMETHODCALLTYPE *InitializeFromMemory)(IWICColorContext *This, const BYTE *pbBuffer, UINT cbBufferSize);
  HRESULT (STDMETHODCALLTYPE *InitializeFromExifColorSpace)(IWICColorContext *This, UINT value);
  HRESULT (STDMETHODCALLTYPE *GetType)(IWICColorContext *This, WICColorContextType *pType);
  HRESULT (STDMETHODCALLTYPE *GetProfileBytes)(IWICColorContext *This, UINT cbBuffer, BYTE *pbBuffer, UINT *pcbActual);
  HRESULT (STDMETHODCALLTYPE *GetExifColorSpace)(IWICColorContext *This, UINT *pValue);
} IWICColorContextVtbl;
interface IWICColorContext {
  const IWICColorContextVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICColorContext_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICColorContext_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICColorContext_Release(This) (This)->lpVtbl->Release(This)
#define IWICColorContext_InitializeFromFilename(This, wzFilename) (This)->lpVtbl->InitializeFromFilename(This, wzFilename)
#define IWICColorContext_InitializeFromMemory(This, pbBuffer, cbBufferSize) (This)->lpVtbl->InitializeFromMemory(This, pbBuffer, cbBufferSize)
#define IWICColorContext_InitializeFromExifColorSpace(This, value) (This)->lpVtbl->InitializeFromExifColorSpace(This, value)
#define IWICColorContext_GetType(This, pType) (This)->lpVtbl->GetType(This, pType)
#define IWICColorContext_GetProfileBytes(This, cbBuffer, pbBuffer, pcbActual) (This)->lpVtbl->GetProfileBytes(This, cbBuffer, pbBuffer, pcbActual)
#define IWICColorContext_GetExifColorSpace(This, pValue) (This)->lpVtbl->GetExifColorSpace(This, pValue)
#endif
#endif

/* IWICBitmapSource */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICBitmapSource : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetSize(UINT *puiWidth, UINT *puiHeight) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetPixelFormat(WICPixelFormatGUID *pPixelFormat) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetResolution(double *pDpiX, double *pDpiY) = 0;
  virtual HRESULT STDMETHODCALLTYPE CopyPalette(IWICPalette *pIPalette) = 0;
  virtual HRESULT STDMETHODCALLTYPE CopyPixels(const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmapSource, 0x00000120, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94)
#endif
#else
typedef struct IWICBitmapSourceVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICBitmapSource *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICBitmapSource *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICBitmapSource *This);
  /* IWICBitmapSource */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICBitmapSource *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICBitmapSource *This, WICPixelFormatGUID *pPixelFormat);
  HRESULT (STDMETHODCALLTYPE *GetResolution)(IWICBitmapSource *This, double *pDpiX, double *pDpiY);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICBitmapSource *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *CopyPixels)(IWICBitmapSource *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer);
} IWICBitmapSourceVtbl;
interface IWICBitmapSource {
  const IWICBitmapSourceVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICBitmapSource_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICBitmapSource_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICBitmapSource_Release(This) (This)->lpVtbl->Release(This)
#define IWICBitmapSource_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICBitmapSource_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#define IWICBitmapSource_GetResolution(This, pDpiX, pDpiY) (This)->lpVtbl->GetResolution(This, pDpiX, pDpiY)
#define IWICBitmapSource_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICBitmapSource_CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer) (This)->lpVtbl->CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer)
#endif
#endif

/* IWICBitmapLock */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICBitmapLock : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetSize(UINT *puiWidth, UINT *puiHeight) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetStride(UINT *pcbStride) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetDataPointer(UINT *pcbBufferSize, WICInProcPointer *ppbData) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetPixelFormat(WICPixelFormatGUID *pPixelFormat) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmapLock, 0x00000123, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94)
#endif
#else
typedef struct IWICBitmapLockVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICBitmapLock *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICBitmapLock *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICBitmapLock *This);
  /* IWICBitmapLock */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICBitmapLock *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetStride)(IWICBitmapLock *This, UINT *pcbStride);
  HRESULT (STDMETHODCALLTYPE *GetDataPointer)(IWICBitmapLock *This, UINT *pcbBufferSize, WICInProcPointer *ppbData);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICBitmapLock *This, WICPixelFormatGUID *pPixelFormat);
} IWICBitmapLockVtbl;
interface IWICBitmapLock {
  const IWICBitmapLockVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICBitmapLock_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICBitmapLock_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICBitmapLock_Release(This) (This)->lpVtbl->Release(This)
#define IWICBitmapLock_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICBitmapLock_GetStride(This, pcbStride) (This)->lpVtbl->GetStride(This, pcbStride)
#define IWICBitmapLock_GetDataPointer(This, pcbBufferSize, ppbData) (This)->lpVtbl->GetDataPointer(This, pcbBufferSize, ppbData)
#define IWICBitmapLock_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#endif
#endif

/* IWICBitmapFlipRotator */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICBitmapFlipRotator : public IWICBitmapSource {
  virtual HRESULT STDMETHODCALLTYPE Initialize(IWICBitmapSource *pISource, WICBitmapTransformOptions options) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmapFlipRotator, 0x5009834f, 0x2d6a, 0x41ce, 0x9e, 0x1b, 0x17, 0xc5, 0xaf, 0xf7, 0xa7, 0x82)
#endif
#else
typedef struct IWICBitmapFlipRotatorVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICBitmapFlipRotator *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICBitmapFlipRotator *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICBitmapFlipRotator *This);
  /* IWICBitmapSource */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICBitmapFlipRotator *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICBitmapFlipRotator *This, WICPixelFormatGUID *pPixelFormat);
  HRESULT (STDMETHODCALLTYPE *GetResolution)(IWICBitmapFlipRotator *This, double *pDpiX, double *pDpiY);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICBitmapFlipRotator *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *CopyPixels)(IWICBitmapFlipRotator *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer);
  /* IWICBitmapFlipRotator */
  HRESULT (STDMETHODCALLTYPE *Initialize)(IWICBitmapFlipRotator *This, IWICBitmapSource *pISource, WICBitmapTransformOptions options);
} IWICBitmapFlipRotatorVtbl;
interface IWICBitmapFlipRotator {
  const IWICBitmapFlipRotatorVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICBitmapFlipRotator_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICBitmapFlipRotator_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICBitmapFlipRotator_Release(This) (This)->lpVtbl->Release(This)
#define IWICBitmapFlipRotator_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICBitmapFlipRotator_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#define IWICBitmapFlipRotator_GetResolution(This, pDpiX, pDpiY) (This)->lpVtbl->GetResolution(This, pDpiX, pDpiY)
#define IWICBitmapFlipRotator_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICBitmapFlipRotator_CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer) (This)->lpVtbl->CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer)
#define IWICBitmapFlipRotator_Initialize(This, pISource, options) (This)->lpVtbl->Initialize(This, pISource, options)
#endif
#endif

/* IWICBitmap */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICBitmap : public IWICBitmapSource {
  virtual HRESULT STDMETHODCALLTYPE Lock(const WICRect *prcLock, DWORD flags, IWICBitmapLock **ppILock) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetPalette(IWICPalette *pIPalette) = 0;
  virtual HRESULT STDMETHODCALLTYPE SetResolution(double dpiX, double dpiY) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmap, 0x00000121, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94)
#endif
#else
typedef struct IWICBitmapVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICBitmap *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICBitmap *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICBitmap *This);
  /* IWICBitmapSource */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICBitmap *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICBitmap *This, WICPixelFormatGUID *pPixelFormat);
  HRESULT (STDMETHODCALLTYPE *GetResolution)(IWICBitmap *This, double *pDpiX, double *pDpiY);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICBitmap *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *CopyPixels)(IWICBitmap *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer);
  /* IWICBitmap */
  HRESULT (STDMETHODCALLTYPE *Lock)(IWICBitmap *This, const WICRect *prcLock, DWORD flags, IWICBitmapLock **ppILock);
  HRESULT (STDMETHODCALLTYPE *SetPalette)(IWICBitmap *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *SetResolution)(IWICBitmap *This, double dpiX, double dpiY);
} IWICBitmapVtbl;
interface IWICBitmap {
  const IWICBitmapVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICBitmap_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICBitmap_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICBitmap_Release(This) (This)->lpVtbl->Release(This)
#define IWICBitmap_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICBitmap_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#define IWICBitmap_GetResolution(This, pDpiX, pDpiY) (This)->lpVtbl->GetResolution(This, pDpiX, pDpiY)
#define IWICBitmap_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICBitmap_CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer) (This)->lpVtbl->CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer)
#define IWICBitmap_Lock(This, prcLock, flags, ppILock) (This)->lpVtbl->Lock(This, prcLock, flags, ppILock)
#define IWICBitmap_SetPalette(This, pIPalette) (This)->lpVtbl->SetPalette(This, pIPalette)
#define IWICBitmap_SetResolution(This, dpiX, dpiY) (This)->lpVtbl->SetResolution(This, dpiX, dpiY)
#endif
#endif

/* IWICPalette */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICPalette : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE InitializePredefined(WICBitmapPaletteType ePaletteType, BOOL fAddTransparentColor) = 0;
  virtual HRESULT STDMETHODCALLTYPE InitializeCustom(WICColor *pColors, UINT cCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE InitializeFromBitmap(IWICBitmapSource *pISurface, UINT cCount, BOOL fAddTransparentColor) = 0;
  virtual HRESULT STDMETHODCALLTYPE InitializeFromPalette(IWICPalette *pIPalette) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetType(WICBitmapPaletteType *pePaletteType) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetColorCount(UINT *pcCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetColors(UINT cCount, WICColor *pColors, UINT *pcActualColors) = 0;
  virtual HRESULT STDMETHODCALLTYPE IsBlackWhite(BOOL *pfIsBlackWhite) = 0;
  virtual HRESULT STDMETHODCALLTYPE IsGrayscale(BOOL *pfIsGrayscale) = 0;
  virtual HRESULT STDMETHODCALLTYPE HasAlpha(BOOL *pfHasAlpha) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICPalette, 0x00000040, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94)
#endif
#else
typedef struct IWICPaletteVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICPalette *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICPalette *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICPalette *This);
  /* IWICPalette */
  HRESULT (STDMETHODCALLTYPE *InitializePredefined)(IWICPalette *This, WICBitmapPaletteType ePaletteType, BOOL fAddTransparentColor);
  HRESULT (STDMETHODCALLTYPE *InitializeCustom)(IWICPalette *This, WICColor *pColors, UINT cCount);
  HRESULT (STDMETHODCALLTYPE *InitializeFromBitmap)(IWICPalette *This, IWICBitmapSource *pISurface, UINT cCount, BOOL fAddTransparentColor);
  HRESULT (STDMETHODCALLTYPE *InitializeFromPalette)(IWICPalette *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *GetType)(IWICPalette *This, WICBitmapPaletteType *pePaletteType);
  HRESULT (STDMETHODCALLTYPE *GetColorCount)(IWICPalette *This, UINT *pcCount);
  HRESULT (STDMETHODCALLTYPE *GetColors)(IWICPalette *This, UINT cCount, WICColor *pColors, UINT *pcActualColors);
  HRESULT (STDMETHODCALLTYPE *IsBlackWhite)(IWICPalette *This, BOOL *pfIsBlackWhite);
  HRESULT (STDMETHODCALLTYPE *IsGrayscale)(IWICPalette *This, BOOL *pfIsGrayscale);
  HRESULT (STDMETHODCALLTYPE *HasAlpha)(IWICPalette *This, BOOL *pfHasAlpha);
} IWICPaletteVtbl;
interface IWICPalette {
  const IWICPaletteVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICPalette_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICPalette_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICPalette_Release(This) (This)->lpVtbl->Release(This)
#define IWICPalette_InitializePredefined(This, ePaletteType, fAddTransparentColor) (This)->lpVtbl->InitializePredefined(This, ePaletteType, fAddTransparentColor)
#define IWICPalette_InitializeCustom(This, pColors, cCount) (This)->lpVtbl->InitializeCustom(This, pColors, cCount)
#define IWICPalette_InitializeFromBitmap(This, pISurface, cCount, fAddTransparentColor) (This)->lpVtbl->InitializeFromBitmap(This, pISurface, cCount, fAddTransparentColor)
#define IWICPalette_InitializeFromPalette(This, pIPalette) (This)->lpVtbl->InitializeFromPalette(This, pIPalette)
#define IWICPalette_GetType(This, pePaletteType) (This)->lpVtbl->GetType(This, pePaletteType)
#define IWICPalette_GetColorCount(This, pcCount) (This)->lpVtbl->GetColorCount(This, pcCount)
#define IWICPalette_GetColors(This, cCount, pColors, pcActualColors) (This)->lpVtbl->GetColors(This, cCount, pColors, pcActualColors)
#define IWICPalette_IsBlackWhite(This, pfIsBlackWhite) (This)->lpVtbl->IsBlackWhite(This, pfIsBlackWhite)
#define IWICPalette_IsGrayscale(This, pfIsGrayscale) (This)->lpVtbl->IsGrayscale(This, pfIsGrayscale)
#define IWICPalette_HasAlpha(This, pfHasAlpha) (This)->lpVtbl->HasAlpha(This, pfHasAlpha)
#endif
#endif

/* IWICMetadataQueryReader */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICMetadataQueryReader : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE GetContainerFormat(GUID *pguidContainerFormat) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetLocation(UINT cchMaxLength, WCHAR *wzNamespace, UINT *pcchActualLength) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMetadataByName(LPCWSTR wzName, PROPVARIANT *pvarValue) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetEnumerator(IEnumString **ppIEnumString) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICMetadataQueryReader, 0x30989668, 0xe1c9, 0x4597, 0xb3, 0x95, 0x45, 0x8e, 0xed, 0xb8, 0x08, 0xdf)
#endif
#else
typedef struct IWICMetadataQueryReaderVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICMetadataQueryReader *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICMetadataQueryReader *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICMetadataQueryReader *This);
  /* IWICMetadataQueryReader */
  HRESULT (STDMETHODCALLTYPE *GetContainerFormat)(IWICMetadataQueryReader *This, GUID *pguidContainerFormat);
  HRESULT (STDMETHODCALLTYPE *GetLocation)(IWICMetadataQueryReader *This, UINT cchMaxLength, WCHAR *wzNamespace, UINT *pcchActualLength);
  HRESULT (STDMETHODCALLTYPE *GetMetadataByName)(IWICMetadataQueryReader *This, LPCWSTR wzName, PROPVARIANT *pvarValue);
  HRESULT (STDMETHODCALLTYPE *GetEnumerator)(IWICMetadataQueryReader *This, IEnumString **ppIEnumString);
} IWICMetadataQueryReaderVtbl;
interface IWICMetadataQueryReader {
  const IWICMetadataQueryReaderVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICMetadataQueryReader_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICMetadataQueryReader_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICMetadataQueryReader_Release(This) (This)->lpVtbl->Release(This)
#define IWICMetadataQueryReader_GetContainerFormat(This, pguidContainerFormat) (This)->lpVtbl->GetContainerFormat(This, pguidContainerFormat)
#define IWICMetadataQueryReader_GetLocation(This, cchMaxLength, wzNamespace, pcchActualLength) (This)->lpVtbl->GetLocation(This, cchMaxLength, wzNamespace, pcchActualLength)
#define IWICMetadataQueryReader_GetMetadataByName(This, wzName, pvarValue) (This)->lpVtbl->GetMetadataByName(This, wzName, pvarValue)
#define IWICMetadataQueryReader_GetEnumerator(This, ppIEnumString) (This)->lpVtbl->GetEnumerator(This, ppIEnumString)
#endif
#endif

/* IWICMetadataQueryWriter */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICMetadataQueryWriter : public IWICMetadataQueryReader {
  virtual HRESULT STDMETHODCALLTYPE SetMetadataByName(LPCWSTR wzName, const PROPVARIANT *pvarValue) = 0;
  virtual HRESULT STDMETHODCALLTYPE RemoveMetadataByName(LPCWSTR wzName) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICMetadataQueryWriter, 0xa721791a, 0x0def, 0x4d06, 0xbd, 0x91, 0x21, 0x18, 0xbf, 0x1d, 0xb1, 0x0b)
#endif
#else
typedef struct IWICMetadataQueryWriterVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICMetadataQueryWriter *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICMetadataQueryWriter *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICMetadataQueryWriter *This);
  /* IWICMetadataQueryReader */
  HRESULT (STDMETHODCALLTYPE *GetContainerFormat)(IWICMetadataQueryWriter *This, GUID *pguidContainerFormat);
  HRESULT (STDMETHODCALLTYPE *GetLocation)(IWICMetadataQueryWriter *This, UINT cchMaxLength, WCHAR *wzNamespace, UINT *pcchActualLength);
  HRESULT (STDMETHODCALLTYPE *GetMetadataByName)(IWICMetadataQueryWriter *This, LPCWSTR wzName, PROPVARIANT *pvarValue);
  HRESULT (STDMETHODCALLTYPE *GetEnumerator)(IWICMetadataQueryWriter *This, IEnumString **ppIEnumString);
  /* IWICMetadataQueryWriter */
  HRESULT (STDMETHODCALLTYPE *SetMetadataByName)(IWICMetadataQueryWriter *This, LPCWSTR wzName, const PROPVARIANT *pvarValue);
  HRESULT (STDMETHODCALLTYPE *RemoveMetadataByName)(IWICMetadataQueryWriter *This, LPCWSTR wzName);
} IWICMetadataQueryWriterVtbl;
interface IWICMetadataQueryWriter {
  const IWICMetadataQueryWriterVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICMetadataQueryWriter_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICMetadataQueryWriter_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICMetadataQueryWriter_Release(This) (This)->lpVtbl->Release(This)
#define IWICMetadataQueryWriter_GetContainerFormat(This, pguidContainerFormat) (This)->lpVtbl->GetContainerFormat(This, pguidContainerFormat)
#define IWICMetadataQueryWriter_GetLocation(This, cchMaxLength, wzNamespace, pcchActualLength) (This)->lpVtbl->GetLocation(This, cchMaxLength, wzNamespace, pcchActualLength)
#define IWICMetadataQueryWriter_GetMetadataByName(This, wzName, pvarValue) (This)->lpVtbl->GetMetadataByName(This, wzName, pvarValue)
#define IWICMetadataQueryWriter_GetEnumerator(This, ppIEnumString) (This)->lpVtbl->GetEnumerator(This, ppIEnumString)
#define IWICMetadataQueryWriter_SetMetadataByName(This, wzName, pvarValue) (This)->lpVtbl->SetMetadataByName(This, wzName, pvarValue)
#define IWICMetadataQueryWriter_RemoveMetadataByName(This, wzName) (This)->lpVtbl->RemoveMetadataByName(This, wzName)
#endif
#endif

/* IWICBitmapFrameDecode */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICBitmapFrameDecode : public IWICBitmapSource {
  virtual HRESULT STDMETHODCALLTYPE GetMetadataQueryReader(IWICMetadataQueryReader **ppIMetadataQueryReader) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetColorContexts(UINT cCount, IWICColorContext **ppIColorContexts, UINT *pcActualCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetThumbnail(IWICBitmapSource **ppIThumbnail) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmapFrameDecode, 0x3b16811b, 0x6a43, 0x4ec9, 0xa8, 0x13, 0x3d, 0x93, 0x0c, 0x13, 0xb9, 0x40)
#endif
#else
typedef struct IWICBitmapFrameDecodeVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICBitmapFrameDecode *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICBitmapFrameDecode *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICBitmapFrameDecode *This);
  /* IWICBitmapSource */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICBitmapFrameDecode *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICBitmapFrameDecode *This, WICPixelFormatGUID *pPixelFormat);
  HRESULT (STDMETHODCALLTYPE *GetResolution)(IWICBitmapFrameDecode *This, double *pDpiX, double *pDpiY);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICBitmapFrameDecode *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *CopyPixels)(IWICBitmapFrameDecode *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer);
  /* IWICBitmapFrameDecode */
  HRESULT (STDMETHODCALLTYPE *GetMetadataQueryReader)(IWICBitmapFrameDecode *This, IWICMetadataQueryReader **ppIMetadataQueryReader);
  HRESULT (STDMETHODCALLTYPE *GetColorContexts)(IWICBitmapFrameDecode *This, UINT cCount, IWICColorContext **ppIColorContexts, UINT *pcActualCount);
  HRESULT (STDMETHODCALLTYPE *GetThumbnail)(IWICBitmapFrameDecode *This, IWICBitmapSource **ppIThumbnail);
} IWICBitmapFrameDecodeVtbl;
interface IWICBitmapFrameDecode {
  const IWICBitmapFrameDecodeVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICBitmapFrameDecode_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICBitmapFrameDecode_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICBitmapFrameDecode_Release(This) (This)->lpVtbl->Release(This)
#define IWICBitmapFrameDecode_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICBitmapFrameDecode_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#define IWICBitmapFrameDecode_GetResolution(This, pDpiX, pDpiY) (This)->lpVtbl->GetResolution(This, pDpiX, pDpiY)
#define IWICBitmapFrameDecode_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICBitmapFrameDecode_CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer) (This)->lpVtbl->CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer)
#define IWICBitmapFrameDecode_GetMetadataQueryReader(This, ppIMetadataQueryReader) (This)->lpVtbl->GetMetadataQueryReader(This, ppIMetadataQueryReader)
#define IWICBitmapFrameDecode_GetColorContexts(This, cCount, ppIColorContexts, pcActualCount) (This)->lpVtbl->GetColorContexts(This, cCount, ppIColorContexts, pcActualCount)
#define IWICBitmapFrameDecode_GetThumbnail(This, ppIThumbnail) (This)->lpVtbl->GetThumbnail(This, ppIThumbnail)
#endif
#endif

/* IWICBitmapDecoder */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICBitmapDecoder : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE QueryCapability(IStream *pIStream, DWORD *pdwCapability) = 0;
  virtual HRESULT STDMETHODCALLTYPE Initialize(IStream *pIStream, WICDecodeOptions cacheOptions) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetContainerFormat(GUID *pguidContainerFormat) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetDecoderInfo(IWICBitmapDecoderInfo **ppIDecoderInfo) = 0;
  virtual HRESULT STDMETHODCALLTYPE CopyPalette(IWICPalette *pIPalette) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMetadataQueryReader(IWICMetadataQueryReader **ppIMetadataQueryReader) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetPreview(IWICBitmapSource **ppIBitmapSource) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetColorContexts(UINT cCount, IWICColorContext **ppIColorContexts, UINT *pcActualCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetThumbnail(IWICBitmapSource **ppIThumbnail) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFrameCount(UINT *pCount) = 0;
  virtual HRESULT STDMETHODCALLTYPE GetFrame(UINT index, IWICBitmapFrameDecode **ppIBitmapFrame) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmapDecoder, 0x9edde9e7, 0x8dee, 0x47ea, 0x99, 0xdf, 0xe6, 0xfa, 0xf2, 0xed, 0x44, 0xbf)
#endif
#else
typedef struct IWICBitmapDecoderVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICBitmapDecoder *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICBitmapDecoder *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICBitmapDecoder *This);
  /* IWICBitmapDecoder */
  HRESULT (STDMETHODCALLTYPE *QueryCapability)(IWICBitmapDecoder *This, IStream *pIStream, DWORD *pdwCapability);
  HRESULT (STDMETHODCALLTYPE *Initialize)(IWICBitmapDecoder *This, IStream *pIStream, WICDecodeOptions cacheOptions);
  HRESULT (STDMETHODCALLTYPE *GetContainerFormat)(IWICBitmapDecoder *This, GUID *pguidContainerFormat);
  HRESULT (STDMETHODCALLTYPE *GetDecoderInfo)(IWICBitmapDecoder *This, IWICBitmapDecoderInfo **ppIDecoderInfo);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICBitmapDecoder *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *GetMetadataQueryReader)(IWICBitmapDecoder *This, IWICMetadataQueryReader **ppIMetadataQueryReader);
  HRESULT (STDMETHODCALLTYPE *GetPreview)(IWICBitmapDecoder *This, IWICBitmapSource **ppIBitmapSource);
  HRESULT (STDMETHODCALLTYPE *GetColorContexts)(IWICBitmapDecoder *This, UINT cCount, IWICColorContext **ppIColorContexts, UINT *pcActualCount);
  HRESULT (STDMETHODCALLTYPE *GetThumbnail)(IWICBitmapDecoder *This, IWICBitmapSource **ppIThumbnail);
  HRESULT (STDMETHODCALLTYPE *GetFrameCount)(IWICBitmapDecoder *This, UINT *pCount);
  HRESULT (STDMETHODCALLTYPE *GetFrame)(IWICBitmapDecoder *This, UINT index, IWICBitmapFrameDecode **ppIBitmapFrame);
} IWICBitmapDecoderVtbl;
interface IWICBitmapDecoder {
  const IWICBitmapDecoderVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICBitmapDecoder_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICBitmapDecoder_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICBitmapDecoder_Release(This) (This)->lpVtbl->Release(This)
#define IWICBitmapDecoder_QueryCapability(This, pIStream, pdwCapability) (This)->lpVtbl->QueryCapability(This, pIStream, pdwCapability)
#define IWICBitmapDecoder_Initialize(This, pIStream, cacheOptions) (This)->lpVtbl->Initialize(This, pIStream, cacheOptions)
#define IWICBitmapDecoder_GetContainerFormat(This, pguidContainerFormat) (This)->lpVtbl->GetContainerFormat(This, pguidContainerFormat)
#define IWICBitmapDecoder_GetDecoderInfo(This, ppIDecoderInfo) (This)->lpVtbl->GetDecoderInfo(This, ppIDecoderInfo)
#define IWICBitmapDecoder_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICBitmapDecoder_GetMetadataQueryReader(This, ppIMetadataQueryReader) (This)->lpVtbl->GetMetadataQueryReader(This, ppIMetadataQueryReader)
#define IWICBitmapDecoder_GetPreview(This, ppIBitmapSource) (This)->lpVtbl->GetPreview(This, ppIBitmapSource)
#define IWICBitmapDecoder_GetColorContexts(This, cCount, ppIColorContexts, pcActualCount) (This)->lpVtbl->GetColorContexts(This, cCount, ppIColorContexts, pcActualCount)
#define IWICBitmapDecoder_GetThumbnail(This, ppIThumbnail) (This)->lpVtbl->GetThumbnail(This, ppIThumbnail)
#define IWICBitmapDecoder_GetFrameCount(This, pCount) (This)->lpVtbl->GetFrameCount(This, pCount)
#define IWICBitmapDecoder_GetFrame(This, index, ppIBitmapFrame) (This)->lpVtbl->GetFrame(This, index, ppIBitmapFrame)
#endif
#endif

/* IWICFormatConverter */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICFormatConverter : public IWICBitmapSource {
  virtual HRESULT STDMETHODCALLTYPE Initialize(IWICBitmapSource *pISource, REFWICPixelFormatGUID dstFormat, WICBitmapDitherType dither, IWICPalette *pIPalette, double alphaThresholdPercent, WICBitmapPaletteType paletteTranslate) = 0;
  virtual HRESULT STDMETHODCALLTYPE CanConvert(REFWICPixelFormatGUID srcPixelFormat, REFWICPixelFormatGUID dstPixelFormat, BOOL *pfCanConvert) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICFormatConverter, 0x00000301, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94)
#endif
#else
typedef struct IWICFormatConverterVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICFormatConverter *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICFormatConverter *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICFormatConverter *This);
  /* IWICBitmapSource */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICFormatConverter *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICFormatConverter *This, WICPixelFormatGUID *pPixelFormat);
  HRESULT (STDMETHODCALLTYPE *GetResolution)(IWICFormatConverter *This, double *pDpiX, double *pDpiY);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICFormatConverter *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *CopyPixels)(IWICFormatConverter *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer);
  /* IWICFormatConverter */
  HRESULT (STDMETHODCALLTYPE *Initialize)(IWICFormatConverter *This, IWICBitmapSource *pISource, REFWICPixelFormatGUID dstFormat, WICBitmapDitherType dither, IWICPalette *pIPalette, double alphaThresholdPercent, WICBitmapPaletteType paletteTranslate);
  HRESULT (STDMETHODCALLTYPE *CanConvert)(IWICFormatConverter *This, REFWICPixelFormatGUID srcPixelFormat, REFWICPixelFormatGUID dstPixelFormat, BOOL *pfCanConvert);
} IWICFormatConverterVtbl;
interface IWICFormatConverter {
  const IWICFormatConverterVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICFormatConverter_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICFormatConverter_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICFormatConverter_Release(This) (This)->lpVtbl->Release(This)
#define IWICFormatConverter_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICFormatConverter_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#define IWICFormatConverter_GetResolution(This, pDpiX, pDpiY) (This)->lpVtbl->GetResolution(This, pDpiX, pDpiY)
#define IWICFormatConverter_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICFormatConverter_CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer) (This)->lpVtbl->CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer)
#define IWICFormatConverter_Initialize(This, pISource, dstFormat, dither, pIPalette, alphaThresholdPercent, paletteTranslate) (This)->lpVtbl->Initialize(This, pISource, dstFormat, dither, pIPalette, alphaThresholdPercent, paletteTranslate)
#define IWICFormatConverter_CanConvert(This, srcPixelFormat, dstPixelFormat, pfCanConvert) (This)->lpVtbl->CanConvert(This, srcPixelFormat, dstPixelFormat, pfCanConvert)
#endif
#endif

/* IWICStream */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICStream : public IStream {
  virtual HRESULT STDMETHODCALLTYPE InitializeFromIStream(IStream *pIStream) = 0;
  virtual HRESULT STDMETHODCALLTYPE InitializeFromFilename(LPCWSTR wzFileName, DWORD dwDesiredAccess) = 0;
  virtual HRESULT STDMETHODCALLTYPE InitializeFromMemory(WICInProcPointer pbBuffer, DWORD cbBufferSize) = 0;
  virtual HRESULT STDMETHODCALLTYPE InitializeFromIStreamRegion(IStream *pIStream, ULARGE_INTEGER ulOffset, ULARGE_INTEGER ulMaxSize) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICStream, 0x135ff860, 0x22b7, 0x4ddf, 0xb0, 0xf6, 0x21, 0x8f, 0x4f, 0x29, 0x9a, 0x43)
#endif
#else
typedef struct IWICStreamVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICStream *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICStream *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICStream *This);
  /* ISequentialStream */
  HRESULT (STDMETHODCALLTYPE *Read)(IWICStream *This, void *pv, ULONG cb, ULONG *pcbRead);
  HRESULT (STDMETHODCALLTYPE *Write)(IWICStream *This, const void *pv, ULONG cb, ULONG *pcbWritten);
  /* IStream */
  HRESULT (STDMETHODCALLTYPE *Seek)(IWICStream *This, LARGE_INTEGER dlibMove, DWORD dwOrigin, ULARGE_INTEGER *plibNewPosition);
  HRESULT (STDMETHODCALLTYPE *SetSize)(IWICStream *This, ULARGE_INTEGER libNewSize);
  HRESULT (STDMETHODCALLTYPE *CopyTo)(IWICStream *This, IStream *pstm, ULARGE_INTEGER cb, ULARGE_INTEGER *pcbRead, ULARGE_INTEGER *pcbWritten);
  HRESULT (STDMETHODCALLTYPE *Commit)(IWICStream *This, DWORD grfCommitFlags);
  HRESULT (STDMETHODCALLTYPE *Revert)(IWICStream *This);
  HRESULT (STDMETHODCALLTYPE *LockRegion)(IWICStream *This, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
  HRESULT (STDMETHODCALLTYPE *UnlockRegion)(IWICStream *This, ULARGE_INTEGER libOffset, ULARGE_INTEGER cb, DWORD dwLockType);
  HRESULT (STDMETHODCALLTYPE *Stat)(IWICStream *This, STATSTG *pstatstg, DWORD grfStatFlag);
  HRESULT (STDMETHODCALLTYPE *Clone)(IWICStream *This, IStream **ppstm);
  /* IWICStream */
  HRESULT (STDMETHODCALLTYPE *InitializeFromIStream)(IWICStream *This, IStream *pIStream);
  HRESULT (STDMETHODCALLTYPE *InitializeFromFilename)(IWICStream *This, LPCWSTR wzFileName, DWORD dwDesiredAccess);
  HRESULT (STDMETHODCALLTYPE *InitializeFromMemory)(IWICStream *This, WICInProcPointer pbBuffer, DWORD cbBufferSize);
  HRESULT (STDMETHODCALLTYPE *InitializeFromIStreamRegion)(IWICStream *This, IStream *pIStream, ULARGE_INTEGER ulOffset, ULARGE_INTEGER ulMaxSize);
} IWICStreamVtbl;
interface IWICStream {
  const IWICStreamVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICStream_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICStream_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICStream_Release(This) (This)->lpVtbl->Release(This)
#define IWICStream_Read(This, pv, cb, pcbRead) (This)->lpVtbl->Read(This, pv, cb, pcbRead)
#define IWICStream_Write(This, pv, cb, pcbWritten) (This)->lpVtbl->Write(This, pv, cb, pcbWritten)
#define IWICStream_Seek(This, dlibMove, dwOrigin, plibNewPosition) (This)->lpVtbl->Seek(This, dlibMove, dwOrigin, plibNewPosition)
#define IWICStream_SetSize(This, libNewSize) (This)->lpVtbl->SetSize(This, libNewSize)
#define IWICStream_CopyTo(This, pstm, cb, pcbRead, pcbWritten) (This)->lpVtbl->CopyTo(This, pstm, cb, pcbRead, pcbWritten)
#define IWICStream_Commit(This, grfCommitFlags) (This)->lpVtbl->Commit(This, grfCommitFlags)
#define IWICStream_Revert(This) (This)->lpVtbl->Revert(This)
#define IWICStream_LockRegion(This, libOffset, cb, dwLockType) (This)->lpVtbl->LockRegion(This, libOffset, cb, dwLockType)
#define IWICStream_UnlockRegion(This, libOffset, cb, dwLockType) (This)->lpVtbl->UnlockRegion(This, libOffset, cb, dwLockType)
#define IWICStream_Stat(This, pstatstg, grfStatFlag) (This)->lpVtbl->Stat(This, pstatstg, grfStatFlag)
#define IWICStream_Clone(This, ppstm) (This)->lpVtbl->Clone(This, ppstm)
#define IWICStream_InitializeFromIStream(This, pIStream) (This)->lpVtbl->InitializeFromIStream(This, pIStream)
#define IWICStream_InitializeFromFilename(This, wzFileName, dwDesiredAccess) (This)->lpVtbl->InitializeFromFilename(This, wzFileName, dwDesiredAccess)
#define IWICStream_InitializeFromMemory(This, pbBuffer, cbBufferSize) (This)->lpVtbl->InitializeFromMemory(This, pbBuffer, cbBufferSize)
#define IWICStream_InitializeFromIStreamRegion(This, pIStream, ulOffset, ulMaxSize) (This)->lpVtbl->InitializeFromIStreamRegion(This, pIStream, ulOffset, ulMaxSize)
#endif
#endif

/* IWICBitmapScaler */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICBitmapScaler : public IWICBitmapSource {
  virtual HRESULT STDMETHODCALLTYPE Initialize(IWICBitmapSource *pISource, UINT uiWidth, UINT uiHeight, WICBitmapInterpolationMode mode) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmapScaler, 0x00000302, 0xa8f2, 0x4877, 0xba, 0x0a, 0xfd, 0x2b, 0x66, 0x45, 0xfb, 0x94)
#endif
#else
typedef struct IWICBitmapScalerVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICBitmapScaler *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICBitmapScaler *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICBitmapScaler *This);
  /* IWICBitmapSource */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICBitmapScaler *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICBitmapScaler *This, WICPixelFormatGUID *pPixelFormat);
  HRESULT (STDMETHODCALLTYPE *GetResolution)(IWICBitmapScaler *This, double *pDpiX, double *pDpiY);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICBitmapScaler *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *CopyPixels)(IWICBitmapScaler *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer);
  /* IWICBitmapScaler */
  HRESULT (STDMETHODCALLTYPE *Initialize)(IWICBitmapScaler *This, IWICBitmapSource *pISource, UINT uiWidth, UINT uiHeight, WICBitmapInterpolationMode mode);
} IWICBitmapScalerVtbl;
interface IWICBitmapScaler {
  const IWICBitmapScalerVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICBitmapScaler_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICBitmapScaler_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICBitmapScaler_Release(This) (This)->lpVtbl->Release(This)
#define IWICBitmapScaler_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICBitmapScaler_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#define IWICBitmapScaler_GetResolution(This, pDpiX, pDpiY) (This)->lpVtbl->GetResolution(This, pDpiX, pDpiY)
#define IWICBitmapScaler_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICBitmapScaler_CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer) (This)->lpVtbl->CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer)
#define IWICBitmapScaler_Initialize(This, pISource, uiWidth, uiHeight, mode) (This)->lpVtbl->Initialize(This, pISource, uiWidth, uiHeight, mode)
#endif
#endif

/* IWICBitmapClipper */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICBitmapClipper : public IWICBitmapSource {
  virtual HRESULT STDMETHODCALLTYPE Initialize(IWICBitmapSource *pISource, const WICRect *prc) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICBitmapClipper, 0xe4fbcf03, 0x223d, 0x4e81, 0x93, 0x33, 0xd6, 0x35, 0x55, 0x6d, 0xd1, 0xb5)
#endif
#else
typedef struct IWICBitmapClipperVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICBitmapClipper *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICBitmapClipper *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICBitmapClipper *This);
  /* IWICBitmapSource */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICBitmapClipper *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICBitmapClipper *This, WICPixelFormatGUID *pPixelFormat);
  HRESULT (STDMETHODCALLTYPE *GetResolution)(IWICBitmapClipper *This, double *pDpiX, double *pDpiY);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICBitmapClipper *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *CopyPixels)(IWICBitmapClipper *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer);
  /* IWICBitmapClipper */
  HRESULT (STDMETHODCALLTYPE *Initialize)(IWICBitmapClipper *This, IWICBitmapSource *pISource, const WICRect *prc);
} IWICBitmapClipperVtbl;
interface IWICBitmapClipper {
  const IWICBitmapClipperVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICBitmapClipper_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICBitmapClipper_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICBitmapClipper_Release(This) (This)->lpVtbl->Release(This)
#define IWICBitmapClipper_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICBitmapClipper_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#define IWICBitmapClipper_GetResolution(This, pDpiX, pDpiY) (This)->lpVtbl->GetResolution(This, pDpiX, pDpiY)
#define IWICBitmapClipper_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICBitmapClipper_CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer) (This)->lpVtbl->CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer)
#define IWICBitmapClipper_Initialize(This, pISource, prc) (This)->lpVtbl->Initialize(This, pISource, prc)
#endif
#endif

/* IWICColorTransform */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICColorTransform : public IWICBitmapSource {
  virtual HRESULT STDMETHODCALLTYPE Initialize(IWICBitmapSource *pIBitmapSource, IWICColorContext *pIContextSource, IWICColorContext *pIContextDest, REFWICPixelFormatGUID pixelFmtDest) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICColorTransform, 0xb66f034f, 0xd0e2, 0x40ab, 0xb4, 0x36, 0x6d, 0xe3, 0x9e, 0x32, 0x1a, 0x94)
#endif
#else
typedef struct IWICColorTransformVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICColorTransform *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICColorTransform *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICColorTransform *This);
  /* IWICBitmapSource */
  HRESULT (STDMETHODCALLTYPE *GetSize)(IWICColorTransform *This, UINT *puiWidth, UINT *puiHeight);
  HRESULT (STDMETHODCALLTYPE *GetPixelFormat)(IWICColorTransform *This, WICPixelFormatGUID *pPixelFormat);
  HRESULT (STDMETHODCALLTYPE *GetResolution)(IWICColorTransform *This, double *pDpiX, double *pDpiY);
  HRESULT (STDMETHODCALLTYPE *CopyPalette)(IWICColorTransform *This, IWICPalette *pIPalette);
  HRESULT (STDMETHODCALLTYPE *CopyPixels)(IWICColorTransform *This, const WICRect *prc, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer);
  /* IWICColorTransform */
  HRESULT (STDMETHODCALLTYPE *Initialize)(IWICColorTransform *This, IWICBitmapSource *pIBitmapSource, IWICColorContext *pIContextSource, IWICColorContext *pIContextDest, REFWICPixelFormatGUID pixelFmtDest);
} IWICColorTransformVtbl;
interface IWICColorTransform {
  const IWICColorTransformVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICColorTransform_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICColorTransform_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICColorTransform_Release(This) (This)->lpVtbl->Release(This)
#define IWICColorTransform_GetSize(This, puiWidth, puiHeight) (This)->lpVtbl->GetSize(This, puiWidth, puiHeight)
#define IWICColorTransform_GetPixelFormat(This, pPixelFormat) (This)->lpVtbl->GetPixelFormat(This, pPixelFormat)
#define IWICColorTransform_GetResolution(This, pDpiX, pDpiY) (This)->lpVtbl->GetResolution(This, pDpiX, pDpiY)
#define IWICColorTransform_CopyPalette(This, pIPalette) (This)->lpVtbl->CopyPalette(This, pIPalette)
#define IWICColorTransform_CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer) (This)->lpVtbl->CopyPixels(This, prc, cbStride, cbBufferSize, pbBuffer)
#define IWICColorTransform_Initialize(This, pIBitmapSource, pIContextSource, pIContextDest, pixelFmtDest) (This)->lpVtbl->Initialize(This, pIBitmapSource, pIContextSource, pIContextDest, pixelFmtDest)
#endif
#endif

/* IWICFastMetadataEncoder */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICFastMetadataEncoder : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE Commit() = 0;
  virtual HRESULT STDMETHODCALLTYPE GetMetadataQueryWriter(IWICMetadataQueryWriter **ppIMetadataQueryWriter) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICFastMetadataEncoder, 0xb84e2c09, 0x78c9, 0x4ac4, 0x8b, 0xd3, 0x52, 0x4a, 0xe1, 0x66, 0x3a, 0x2f)
#endif
#else
typedef struct IWICFastMetadataEncoderVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICFastMetadataEncoder *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICFastMetadataEncoder *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICFastMetadataEncoder *This);
  /* IWICFastMetadataEncoder */
  HRESULT (STDMETHODCALLTYPE *Commit)(IWICFastMetadataEncoder *This);
  HRESULT (STDMETHODCALLTYPE *GetMetadataQueryWriter)(IWICFastMetadataEncoder *This, IWICMetadataQueryWriter **ppIMetadataQueryWriter);
} IWICFastMetadataEncoderVtbl;
interface IWICFastMetadataEncoder {
  const IWICFastMetadataEncoderVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICFastMetadataEncoder_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICFastMetadataEncoder_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICFastMetadataEncoder_Release(This) (This)->lpVtbl->Release(This)
#define IWICFastMetadataEncoder_Commit(This) (This)->lpVtbl->Commit(This)
#define IWICFastMetadataEncoder_GetMetadataQueryWriter(This, ppIMetadataQueryWriter) (This)->lpVtbl->GetMetadataQueryWriter(This, ppIMetadataQueryWriter)
#endif
#endif

/* IWICImagingFactory */
#if defined(__cplusplus) && !defined(CINTERFACE)
interface IWICImagingFactory : public IUnknown {
  virtual HRESULT STDMETHODCALLTYPE CreateDecoderFromFilename(LPCWSTR wzFilename, const GUID *pguidVendor, DWORD dwDesiredAccess, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateDecoderFromStream(IStream *pIStream, const GUID *pguidVendor, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateDecoderFromFileHandle(ULONG_PTR hFile, const GUID *pguidVendor, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateComponentInfo(REFCLSID clsidComponent, IWICComponentInfo **ppIInfo) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateDecoder(REFGUID guidContainerFormat, const GUID *pguidVendor, IWICBitmapDecoder **ppIDecoder) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateEncoder(REFGUID guidContainerFormat, const GUID *pguidVendor, IWICBitmapEncoder **ppIEncoder) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreatePalette(IWICPalette **ppIPalette) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateFormatConverter(IWICFormatConverter **ppIFormatConverter) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapScaler(IWICBitmapScaler **ppIBitmapScaler) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapClipper(IWICBitmapClipper **ppIBitmapClipper) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapFlipRotator(IWICBitmapFlipRotator **ppIBitmapFlipRotator) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateStream(IWICStream **ppIWICStream) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateColorContext(IWICColorContext **ppIWICColorContext) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateColorTransformer(IWICColorTransform **ppIWICColorTransform) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmap(UINT uiWidth, UINT uiHeight, REFWICPixelFormatGUID pixelFormat, WICBitmapCreateCacheOption option, IWICBitmap **ppIBitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapFromSource(IWICBitmapSource *pIBitmapSource, WICBitmapCreateCacheOption option, IWICBitmap **ppIBitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapFromSourceRect(IWICBitmapSource *pIBitmapSource, UINT x, UINT y, UINT width, UINT height, IWICBitmap **ppIBitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapFromMemory(UINT uiWidth, UINT uiHeight, REFWICPixelFormatGUID pixelFormat, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer, IWICBitmap **ppIBitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapFromHBITMAP(HBITMAP hBitmap, HPALETTE hPalette, WICBitmapAlphaChannelOption options, IWICBitmap **ppIBitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateBitmapFromHICON(HICON hIcon, IWICBitmap **ppIBitmap) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateComponentEnumerator(DWORD componentTypes, DWORD options, IEnumUnknown **ppIEnumUnknown) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateFastMetadataEncoderFromDecoder(IWICBitmapDecoder *pIDecoder, IWICFastMetadataEncoder **ppIFastEncoder) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateFastMetadataEncoderFromFrameDecode(IWICBitmapFrameDecode *pIFrameDecoder, IWICFastMetadataEncoder **ppIFastEncoder) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateQueryWriter(REFGUID guidMetadataFormat, const GUID *pguidVendor, IWICMetadataQueryWriter **ppIQueryWriter) = 0;
  virtual HRESULT STDMETHODCALLTYPE CreateQueryWriterFromReader(IWICMetadataQueryReader *pIQueryReader, const GUID *pguidVendor, IWICMetadataQueryWriter **ppIQueryWriter) = 0;
};
#ifdef __CRT_UUID_DECL
__CRT_UUID_DECL(IWICImagingFactory, 0xec5ec8a9, 0xc395, 0x4314, 0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70)
#endif
#else
typedef struct IWICImagingFactoryVtbl {
  /* IUnknown */
  HRESULT (STDMETHODCALLTYPE *QueryInterface)(IWICImagingFactory *This, REFIID riid, void **ppvObject);
  ULONG (STDMETHODCALLTYPE *AddRef)(IWICImagingFactory *This);
  ULONG (STDMETHODCALLTYPE *Release)(IWICImagingFactory *This);
  /* IWICImagingFactory */
  HRESULT (STDMETHODCALLTYPE *CreateDecoderFromFilename)(IWICImagingFactory *This, LPCWSTR wzFilename, const GUID *pguidVendor, DWORD dwDesiredAccess, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder);
  HRESULT (STDMETHODCALLTYPE *CreateDecoderFromStream)(IWICImagingFactory *This, IStream *pIStream, const GUID *pguidVendor, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder);
  HRESULT (STDMETHODCALLTYPE *CreateDecoderFromFileHandle)(IWICImagingFactory *This, ULONG_PTR hFile, const GUID *pguidVendor, WICDecodeOptions metadataOptions, IWICBitmapDecoder **ppIDecoder);
  HRESULT (STDMETHODCALLTYPE *CreateComponentInfo)(IWICImagingFactory *This, REFCLSID clsidComponent, IWICComponentInfo **ppIInfo);
  HRESULT (STDMETHODCALLTYPE *CreateDecoder)(IWICImagingFactory *This, REFGUID guidContainerFormat, const GUID *pguidVendor, IWICBitmapDecoder **ppIDecoder);
  HRESULT (STDMETHODCALLTYPE *CreateEncoder)(IWICImagingFactory *This, REFGUID guidContainerFormat, const GUID *pguidVendor, IWICBitmapEncoder **ppIEncoder);
  HRESULT (STDMETHODCALLTYPE *CreatePalette)(IWICImagingFactory *This, IWICPalette **ppIPalette);
  HRESULT (STDMETHODCALLTYPE *CreateFormatConverter)(IWICImagingFactory *This, IWICFormatConverter **ppIFormatConverter);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapScaler)(IWICImagingFactory *This, IWICBitmapScaler **ppIBitmapScaler);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapClipper)(IWICImagingFactory *This, IWICBitmapClipper **ppIBitmapClipper);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFlipRotator)(IWICImagingFactory *This, IWICBitmapFlipRotator **ppIBitmapFlipRotator);
  HRESULT (STDMETHODCALLTYPE *CreateStream)(IWICImagingFactory *This, IWICStream **ppIWICStream);
  HRESULT (STDMETHODCALLTYPE *CreateColorContext)(IWICImagingFactory *This, IWICColorContext **ppIWICColorContext);
  HRESULT (STDMETHODCALLTYPE *CreateColorTransformer)(IWICImagingFactory *This, IWICColorTransform **ppIWICColorTransform);
  HRESULT (STDMETHODCALLTYPE *CreateBitmap)(IWICImagingFactory *This, UINT uiWidth, UINT uiHeight, REFWICPixelFormatGUID pixelFormat, WICBitmapCreateCacheOption option, IWICBitmap **ppIBitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromSource)(IWICImagingFactory *This, IWICBitmapSource *pIBitmapSource, WICBitmapCreateCacheOption option, IWICBitmap **ppIBitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromSourceRect)(IWICImagingFactory *This, IWICBitmapSource *pIBitmapSource, UINT x, UINT y, UINT width, UINT height, IWICBitmap **ppIBitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromMemory)(IWICImagingFactory *This, UINT uiWidth, UINT uiHeight, REFWICPixelFormatGUID pixelFormat, UINT cbStride, UINT cbBufferSize, BYTE *pbBuffer, IWICBitmap **ppIBitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromHBITMAP)(IWICImagingFactory *This, HBITMAP hBitmap, HPALETTE hPalette, WICBitmapAlphaChannelOption options, IWICBitmap **ppIBitmap);
  HRESULT (STDMETHODCALLTYPE *CreateBitmapFromHICON)(IWICImagingFactory *This, HICON hIcon, IWICBitmap **ppIBitmap);
  HRESULT (STDMETHODCALLTYPE *CreateComponentEnumerator)(IWICImagingFactory *This, DWORD componentTypes, DWORD options, IEnumUnknown **ppIEnumUnknown);
  HRESULT (STDMETHODCALLTYPE *CreateFastMetadataEncoderFromDecoder)(IWICImagingFactory *This, IWICBitmapDecoder *pIDecoder, IWICFastMetadataEncoder **ppIFastEncoder);
  HRESULT (STDMETHODCALLTYPE *CreateFastMetadataEncoderFromFrameDecode)(IWICImagingFactory *This, IWICBitmapFrameDecode *pIFrameDecoder, IWICFastMetadataEncoder **ppIFastEncoder);
  HRESULT (STDMETHODCALLTYPE *CreateQueryWriter)(IWICImagingFactory *This, REFGUID guidMetadataFormat, const GUID *pguidVendor, IWICMetadataQueryWriter **ppIQueryWriter);
  HRESULT (STDMETHODCALLTYPE *CreateQueryWriterFromReader)(IWICImagingFactory *This, IWICMetadataQueryReader *pIQueryReader, const GUID *pguidVendor, IWICMetadataQueryWriter **ppIQueryWriter);
} IWICImagingFactoryVtbl;
interface IWICImagingFactory {
  const IWICImagingFactoryVtbl *lpVtbl;
};
#ifdef COBJMACROS
#define IWICImagingFactory_QueryInterface(This, riid, ppvObject) (This)->lpVtbl->QueryInterface(This, riid, ppvObject)
#define IWICImagingFactory_AddRef(This) (This)->lpVtbl->AddRef(This)
#define IWICImagingFactory_Release(This) (This)->lpVtbl->Release(This)
#define IWICImagingFactory_CreateDecoderFromFilename(This, wzFilename, pguidVendor, dwDesiredAccess, metadataOptions, ppIDecoder) (This)->lpVtbl->CreateDecoderFromFilename(This, wzFilename, pguidVendor, dwDesiredAccess, metadataOptions, ppIDecoder)
#define IWICImagingFactory_CreateDecoderFromStream(This, pIStream, pguidVendor, metadataOptions, ppIDecoder) (This)->lpVtbl->CreateDecoderFromStream(This, pIStream, pguidVendor, metadataOptions, ppIDecoder)
#define IWICImagingFactory_CreateDecoderFromFileHandle(This, hFile, pguidVendor, metadataOptions, ppIDecoder) (This)->lpVtbl->CreateDecoderFromFileHandle(This, hFile, pguidVendor, metadataOptions, ppIDecoder)
#define IWICImagingFactory_CreateComponentInfo(This, clsidComponent, ppIInfo) (This)->lpVtbl->CreateComponentInfo(This, clsidComponent, ppIInfo)
#define IWICImagingFactory_CreateDecoder(This, guidContainerFormat, pguidVendor, ppIDecoder) (This)->lpVtbl->CreateDecoder(This, guidContainerFormat, pguidVendor, ppIDecoder)
#define IWICImagingFactory_CreateEncoder(This, guidContainerFormat, pguidVendor, ppIEncoder) (This)->lpVtbl->CreateEncoder(This, guidContainerFormat, pguidVendor, ppIEncoder)
#define IWICImagingFactory_CreatePalette(This, ppIPalette) (This)->lpVtbl->CreatePalette(This, ppIPalette)
#define IWICImagingFactory_CreateFormatConverter(This, ppIFormatConverter) (This)->lpVtbl->CreateFormatConverter(This, ppIFormatConverter)
#define IWICImagingFactory_CreateBitmapScaler(This, ppIBitmapScaler) (This)->lpVtbl->CreateBitmapScaler(This, ppIBitmapScaler)
#define IWICImagingFactory_CreateBitmapClipper(This, ppIBitmapClipper) (This)->lpVtbl->CreateBitmapClipper(This, ppIBitmapClipper)
#define IWICImagingFactory_CreateBitmapFlipRotator(This, ppIBitmapFlipRotator) (This)->lpVtbl->CreateBitmapFlipRotator(This, ppIBitmapFlipRotator)
#define IWICImagingFactory_CreateStream(This, ppIWICStream) (This)->lpVtbl->CreateStream(This, ppIWICStream)
#define IWICImagingFactory_CreateColorContext(This, ppIWICColorContext) (This)->lpVtbl->CreateColorContext(This, ppIWICColorContext)
#define IWICImagingFactory_CreateColorTransformer(This, ppIWICColorTransform) (This)->lpVtbl->CreateColorTransformer(This, ppIWICColorTransform)
#define IWICImagingFactory_CreateBitmap(This, uiWidth, uiHeight, pixelFormat, option, ppIBitmap) (This)->lpVtbl->CreateBitmap(This, uiWidth, uiHeight, pixelFormat, option, ppIBitmap)
#define IWICImagingFactory_CreateBitmapFromSource(This, pIBitmapSource, option, ppIBitmap) (This)->lpVtbl->CreateBitmapFromSource(This, pIBitmapSource, option, ppIBitmap)
#define IWICImagingFactory_CreateBitmapFromSourceRect(This, pIBitmapSource, x, y, width, height, ppIBitmap) (This)->lpVtbl->CreateBitmapFromSourceRect(This, pIBitmapSource, x, y, width, height, ppIBitmap)
#define IWICImagingFactory_CreateBitmapFromMemory(This, uiWidth, uiHeight, pixelFormat, cbStride, cbBufferSize, pbBuffer, ppIBitmap) (This)->lpVtbl->CreateBitmapFromMemory(This, uiWidth, uiHeight, pixelFormat, cbStride, cbBufferSize, pbBuffer, ppIBitmap)
#define IWICImagingFactory_CreateBitmapFromHBITMAP(This, hBitmap, hPalette, options, ppIBitmap) (This)->lpVtbl->CreateBitmapFromHBITMAP(This, hBitmap, hPalette, options, ppIBitmap)
#define IWICImagingFactory_CreateBitmapFromHICON(This, hIcon, ppIBitmap) (This)->lpVtbl->CreateBitmapFromHICON(This, hIcon, ppIBitmap)
#define IWICImagingFactory_CreateComponentEnumerator(This, componentTypes, options, ppIEnumUnknown) (This)->lpVtbl->CreateComponentEnumerator(This, componentTypes, options, ppIEnumUnknown)
#define IWICImagingFactory_CreateFastMetadataEncoderFromDecoder(This, pIDecoder, ppIFastEncoder) (This)->lpVtbl->CreateFastMetadataEncoderFromDecoder(This, pIDecoder, ppIFastEncoder)
#define IWICImagingFactory_CreateFastMetadataEncoderFromFrameDecode(This, pIFrameDecoder, ppIFastEncoder) (This)->lpVtbl->CreateFastMetadataEncoderFromFrameDecode(This, pIFrameDecoder, ppIFastEncoder)
#define IWICImagingFactory_CreateQueryWriter(This, guidMetadataFormat, pguidVendor, ppIQueryWriter) (This)->lpVtbl->CreateQueryWriter(This, guidMetadataFormat, pguidVendor, ppIQueryWriter)
#define IWICImagingFactory_CreateQueryWriterFromReader(This, pIQueryReader, pguidVendor, ppIQueryWriter) (This)->lpVtbl->CreateQueryWriterFromReader(This, pIQueryReader, pguidVendor, ppIQueryWriter)
#endif
#endif

/* END GENERATED INTERFACES */

#ifdef __cplusplus
extern "C" {
#endif

/* Makes an imaging factory of softgfx (IWICImagingFactory). It has
 * the same result as CoCreateInstance with CLSID_WICImagingFactory, but
 * it does not use COM. */
HRESULT WINAPI SgfxWICCreateImagingFactory(REFIID riid, void **factory);

#ifdef __cplusplus
}
#endif

#endif /* SGFX_WINCODEC_H */
