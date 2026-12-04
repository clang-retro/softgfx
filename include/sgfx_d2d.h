/* sgfx_d2d.h - the entry points of softgfx Direct2D and DirectWrite.
 *
 * These functions have the same parameters as D2D1CreateFactory of
 * d2d1.dll and DWriteCreateFactory of dwrite.dll. A program can use
 * them when the system has no Direct2D (Windows XP), or when the
 * Direct2D of the system cannot make a render target (Wine without a
 * GPU). MFC gets them with AfxSetD2DFallback.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_D2D_H
#define SGFX_D2D_H

#include "d2d1.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Makes a Direct2D factory of softgfx (ID2D1Factory). */
HRESULT WINAPI SgfxD2D1CreateFactory(D2D1_FACTORY_TYPE factoryType, REFIID riid,
                                     const D2D1_FACTORY_OPTIONS *pFactoryOptions, void **ppIFactory);

/* Makes a DirectWrite factory of softgfx (IDWriteFactory). factoryType
 * is a DWRITE_FACTORY_TYPE. A shared factory is one static object; an
 * isolated factory is a new object. */
HRESULT WINAPI SgfxDWriteCreateFactory(int factoryType, REFIID iid, IUnknown **factory);

/* Makes a render target that draws into memory of the caller. The
 * memory has height rows of pitch bytes. Each pixel has 4 bytes: blue,
 * green, red and alpha (DXGI_FORMAT_B8G8R8A8_UNORM, premultiplied or
 * ignored alpha as in props). EndDraw writes the pixels to the memory;
 * BeginDraw reads them. Use it to draw into a DIB of a GDI that is not
 * the GDI of softgfx. */
HRESULT WINAPI SgfxD2D1CreateMemoryRenderTarget(ID2D1Factory *factory,
                                                const D2D1_RENDER_TARGET_PROPERTIES *props, UINT32 width,
                                                UINT32 height, void *bits, INT32 pitch,
                                                ID2D1RenderTarget **target);

/* The matrix functions of d2d1.dll. */
void WINAPI SgfxD2D1MakeRotateMatrix(FLOAT angle, D2D1_POINT_2F center, D2D1_MATRIX_3X2_F *matrix);
void WINAPI SgfxD2D1MakeSkewMatrix(FLOAT angleX, FLOAT angleY, D2D1_POINT_2F center,
                                   D2D1_MATRIX_3X2_F *matrix);
BOOL WINAPI SgfxD2D1IsMatrixInvertible(const D2D1_MATRIX_3X2_F *matrix);
BOOL WINAPI SgfxD2D1InvertMatrix(D2D1_MATRIX_3X2_F *matrix);

#ifdef __cplusplus
}
#endif

#endif /* SGFX_D2D_H */
