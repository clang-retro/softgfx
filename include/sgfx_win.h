/* sgfx_win.h - the Windows types and the small GDI subset of softgfx.
 *
 * On Windows (Win16 and Win32), this header includes <windows.h> and
 * declares nothing more. On the other systems, it declares the Windows
 * types that wing.h and ddraw.h use, the COM macros, and a small subset
 * of GDI that softgfx implements: device contexts, bitmaps, palettes and
 * pattern brushes. A window (HWND) comes from SgfxCreateWindow in
 * softgfx.h.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_WIN_H
#define SGFX_WIN_H

#if defined(_WIN32) || defined(_WINDOWS) || defined(__WINDOWS__)
#define SGFX_WINDOWS 1
#include <windows.h>
/* Windows 3.x has no DIBs with masks; softgfx WinG accepts them. */
#ifndef BI_BITFIELDS
#define BI_BITFIELDS 3L
#endif
/* Windows 3.x has no UINT_PTR. */
#if !defined(_WIN32) && !defined(SGFX_UINT_PTR_DEFINED)
#define SGFX_UINT_PTR_DEFINED
typedef DWORD UINT_PTR;
#endif
#else

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FAR
#define NEAR
#define WINAPI
#define PASCAL
#define CALLBACK
#define CDECL

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint32_t ULONG;
typedef int16_t SHORT;
typedef uint16_t USHORT;
typedef int BOOL;
typedef unsigned int UINT;
typedef char CHAR;
typedef uint16_t WCHAR;
typedef int32_t HRESULT;
typedef int32_t SCODE;
typedef DWORD COLORREF;
typedef void VOID;
typedef float FLOAT;
typedef int INT;
typedef uint8_t UINT8;
typedef uint16_t UINT16;
typedef int16_t INT16;
typedef uint32_t UINT32;
typedef int32_t INT32;
typedef uint64_t UINT64;
typedef int64_t INT64;
typedef uintptr_t UINT_PTR;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef char *LPSTR;
typedef const char *LPCSTR;
typedef WCHAR *LPWSTR;
typedef const WCHAR *LPCWSTR;
typedef BYTE *LPBYTE;
typedef WORD *LPWORD;
typedef DWORD *LPDWORD;
typedef LONG *LPLONG;
typedef BOOL *LPBOOL;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;

typedef void *HANDLE;
typedef struct sgfx_window *HWND;
typedef struct sgfx_dc *HDC;
typedef struct sgfx_gdiobj *HGDIOBJ;
typedef HGDIOBJ HBITMAP;
typedef HGDIOBJ HPALETTE;
typedef HGDIOBJ HBRUSH;
typedef void *HINSTANCE;
typedef void *HMODULE;
typedef void *HRSRC;

#define MAKEWORD(a, b) ((WORD)(((BYTE)(a)) | ((WORD)((BYTE)(b))) << 8))
#define MAKELONG(a, b) ((LONG)(((WORD)(a)) | ((DWORD)((WORD)(b))) << 16))
#define LOWORD(l) ((WORD)(l))
#define HIWORD(l) ((WORD)(((DWORD)(l) >> 16) & 0xFFFF))
#define LOBYTE(w) ((BYTE)(w))
#define HIBYTE(w) ((BYTE)(((WORD)(w) >> 8) & 0xFF))
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#define GetRValue(c) ((BYTE)(c))
#define GetGValue(c) ((BYTE)(((WORD)(c)) >> 8))
#define GetBValue(c) ((BYTE)((c) >> 16))

typedef struct tagRECT {
  LONG left, top, right, bottom;
} RECT, *LPRECT, *PRECT;
typedef const RECT *LPCRECT;

typedef struct tagPOINT {
  LONG x, y;
} POINT, *LPPOINT, *PPOINT;

typedef struct tagSIZE {
  LONG cx, cy;
} SIZE, *LPSIZE, *PSIZE;

/* A 64-bit signed value with its two 32-bit parts. */
typedef union _LARGE_INTEGER {
  struct {
#if defined(__BIG_ENDIAN__) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    LONG HighPart;
    DWORD LowPart;
#else
    DWORD LowPart;
    LONG HighPart;
#endif
  } u;
  int64_t QuadPart;
} LARGE_INTEGER, *PLARGE_INTEGER;

typedef struct tagRGBQUAD {
  BYTE rgbBlue, rgbGreen, rgbRed, rgbReserved;
} RGBQUAD, *LPRGBQUAD;

typedef struct tagBITMAPINFOHEADER {
  DWORD biSize;
  LONG biWidth;
  LONG biHeight;
  WORD biPlanes;
  WORD biBitCount;
  DWORD biCompression;
  DWORD biSizeImage;
  LONG biXPelsPerMeter;
  LONG biYPelsPerMeter;
  DWORD biClrUsed;
  DWORD biClrImportant;
} BITMAPINFOHEADER, *LPBITMAPINFOHEADER, *PBITMAPINFOHEADER;

typedef struct tagBITMAPINFO {
  BITMAPINFOHEADER bmiHeader;
  RGBQUAD bmiColors[1];
} BITMAPINFO, *LPBITMAPINFO, *PBITMAPINFO;

#define BI_RGB 0L
#define BI_RLE8 1L
#define BI_RLE4 2L
#define BI_BITFIELDS 3L
#define DIB_RGB_COLORS 0
#define DIB_PAL_COLORS 1

typedef struct tagPALETTEENTRY {
  BYTE peRed, peGreen, peBlue, peFlags;
} PALETTEENTRY, *LPPALETTEENTRY, *PPALETTEENTRY;

typedef struct tagLOGPALETTE {
  WORD palVersion;
  WORD palNumEntries;
  PALETTEENTRY palPalEntry[1];
} LOGPALETTE, *LPLOGPALETTE, *PLOGPALETTE;

#define PC_RESERVED 0x01
#define PC_EXPLICIT 0x02
#define PC_NOCOLLAPSE 0x04

/* Raster operations of PatBlt. */
#define PATCOPY 0x00F00021L
#define BLACKNESS 0x00000042L
#define WHITENESS 0x00FF0062L
#define SRCCOPY 0x00CC0020L

#define GDI_ERROR 0xFFFFFFFFL

/* GUIDs and COM. */
typedef struct _GUID {
  DWORD Data1;
  WORD Data2;
  WORD Data3;
  BYTE Data4[8];
} GUID, *LPGUID;
typedef GUID IID;
typedef GUID CLSID;
typedef IID *LPIID;
typedef CLSID *LPCLSID;
#ifdef __cplusplus
#define REFGUID const GUID &
#define REFIID const IID &
#define REFCLSID const CLSID &
#else
#define REFGUID const GUID *
#define REFIID const IID *
#define REFCLSID const CLSID *
#endif

#ifdef INITGUID
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8)                               \
  const GUID name = {l, w1, w2, {b1, b2, b3, b4, b5, b6, b7, b8}}
#else
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) extern const GUID name
#endif

#define SUCCEEDED(hr) ((HRESULT)(hr) >= 0)
#define FAILED(hr) ((HRESULT)(hr) < 0)
#define MAKE_HRESULT(sev, fac, code)                                                               \
  ((HRESULT)(((uint32_t)(sev) << 31) | ((uint32_t)(fac) << 16) | ((uint32_t)(code))))
#define S_OK ((HRESULT)0L)
#define S_FALSE ((HRESULT)1L)
#define E_NOTIMPL ((HRESULT)0x80004001L)
#define E_NOINTERFACE ((HRESULT)0x80004002L)
#define E_POINTER ((HRESULT)0x80004003L)
#define E_FAIL ((HRESULT)0x80004005L)
#define E_OUTOFMEMORY ((HRESULT)0x8007000EL)
#define E_INVALIDARG ((HRESULT)0x80070057L)
#define CLASS_E_NOAGGREGATION ((HRESULT)0x80040110L)

#define STDMETHODCALLTYPE
#define STDMETHODIMP HRESULT STDMETHODCALLTYPE
#define STDMETHODIMP_(type) type STDMETHODCALLTYPE
#define STDAPI HRESULT WINAPI
#ifndef interface
#define interface struct
#endif
#define PURE
#define THIS_ INTERFACE *This,
#define THIS INTERFACE *This
#define STDMETHOD(method) HRESULT(STDMETHODCALLTYPE *method)
#define STDMETHOD_(type, method) type(STDMETHODCALLTYPE *method)
#define DECLARE_INTERFACE(iface)                                                                   \
  typedef interface iface {                                                                        \
    const struct iface##Vtbl *lpVtbl;                                                              \
  } iface;                                                                                         \
  typedef struct iface##Vtbl iface##Vtbl;                                                          \
  struct iface##Vtbl
#define DECLARE_INTERFACE_(iface, baseiface) DECLARE_INTERFACE(iface)

#undef INTERFACE
#if defined(__cplusplus) && !defined(CINTERFACE)
/* In C++, IUnknown is a class with virtual functions, so that the
 * interfaces of Direct2D and DirectWrite (d2d1.h, dwrite.h) can derive
 * from it. The other headers of softgfx declare their interfaces as
 * structures with a vtable pointer in C and C++. */
interface IUnknown {
  virtual HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) = 0;
  virtual ULONG STDMETHODCALLTYPE AddRef(void) = 0;
  virtual ULONG STDMETHODCALLTYPE Release(void) = 0;
};
#else
#define INTERFACE IUnknown
DECLARE_INTERFACE(IUnknown) {
  STDMETHOD(QueryInterface)(THIS_ REFIID riid, LPVOID *ppv) PURE;
  STDMETHOD_(ULONG, AddRef)(THIS) PURE;
  STDMETHOD_(ULONG, Release)(THIS) PURE;
};
#undef INTERFACE
#endif
typedef IUnknown *LPUNKNOWN;

/* Event objects. softgfx implements them for the notifications of
 * DirectInput and DirectSound. An event is signaled or not signaled.
 * An event that is not manual reset goes back to not signaled when a
 * wait ends. */
#define INFINITE 0xFFFFFFFFUL
#define WAIT_OBJECT_0 0x00000000UL
#define WAIT_TIMEOUT 0x00000102UL
#define WAIT_FAILED 0xFFFFFFFFUL
/* Makes an event. attrs and name must be NULL. Gives NULL on failure. */
HANDLE WINAPI CreateEventA(LPVOID attrs, BOOL manual, BOOL initial, LPCSTR name);
#define CreateEvent CreateEventA
/* Sets an event to signaled. */
BOOL WINAPI SetEvent(HANDLE h);
/* Sets an event to not signaled. */
BOOL WINAPI ResetEvent(HANDLE h);
/* Waits at most ms milliseconds (or INFINITE) until the event is
 * signaled. Gives WAIT_OBJECT_0 or WAIT_TIMEOUT. */
DWORD WINAPI WaitForSingleObject(HANDLE h, DWORD ms);
/* Destroys an event. */
BOOL WINAPI CloseHandle(HANDLE h);

/* The GDI subset. These functions operate on the device contexts of
 * softgfx: a memory DC (CreateCompatibleDC, WinGCreateDC) or the DC of a
 * softgfx window (GetDC). */

/* Gives the DC of a window. Call ReleaseDC when the DC is not
 * necessary. Gives NULL on failure. */
HDC WINAPI GetDC(HWND hwnd);
/* Releases a DC from GetDC. Gives 1 on success. */
int WINAPI ReleaseDC(HWND hwnd, HDC hdc);
/* Makes a memory DC. It holds no bitmap until SelectObject. */
HDC WINAPI CreateCompatibleDC(HDC hdc);
/* Destroys a memory DC. */
BOOL WINAPI DeleteDC(HDC hdc);
/* Selects a bitmap or a brush into a DC. Gives the old object of the
 * same type, or NULL. */
HGDIOBJ WINAPI SelectObject(HDC hdc, HGDIOBJ obj);
/* Destroys a bitmap, a brush or a palette. Do not destroy an object
 * that a DC holds. */
BOOL WINAPI DeleteObject(HGDIOBJ obj);
/* Makes a logical palette. */
HPALETTE WINAPI CreatePalette(const LOGPALETTE *lp);
/* Gives the entries of a palette. Gives the number of entries. */
UINT WINAPI GetPaletteEntries(HPALETTE pal, UINT start, UINT count, LPPALETTEENTRY out);
/* Changes the entries of a palette. Gives the number of entries. */
UINT WINAPI SetPaletteEntries(HPALETTE pal, UINT start, UINT count, const PALETTEENTRY *in);
/* Selects a palette into a DC. Gives the old palette. */
HPALETTE WINAPI SelectPalette(HDC hdc, HPALETTE pal, BOOL background);
/* Sends the palette of a window DC to the display. Gives the number of
 * entries. */
UINT WINAPI RealizePalette(HDC hdc);
/* Fills a rectangle of the bitmap in a memory DC with the brush of the
 * DC (PATCOPY), with black (BLACKNESS) or with white (WHITENESS). */
BOOL WINAPI PatBlt(HDC hdc, int x, int y, int w, int h, DWORD rop);

#ifdef __cplusplus
}
#endif

#endif /* not Windows */

#endif /* SGFX_WIN_H */
