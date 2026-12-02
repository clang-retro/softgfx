/* device.c - the devices of retained mode.
 *
 * A device draws with a Direct3D device (IDirect3DDevice2) on a
 * DirectDraw surface:
 *   - CreateDeviceFromSurface: the surface of the program. The device
 *     attaches a Z-buffer when the surface has none.
 *   - CreateDeviceFromD3D: the Direct3D device of the program.
 *   - CreateDeviceFromClipper: a surface that the device makes. Update
 *     copies it to the window of the clipper.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "d3drm_int.h"

/* Releases a COM interface pointer and sets it to NULL. */
#define RELEASE(p)                                                                                 \
  do {                                                                                             \
    if (p) {                                                                                       \
      (p)->lpVtbl->Release(p);                                                                     \
      (p) = NULL;                                                                                  \
    }                                                                                              \
  } while (0)

/* Releases the Direct3D and DirectDraw objects of a device. */
static void dev_close(rm_dev *d) {
  rm_dev_drop_textures(d);
  RELEASE(d->d3ddev);
  RELEASE(d->d3d);
  RELEASE(d->zbuf);
  RELEASE(d->target);
  RELEASE(d->primary);
  RELEASE(d->clipper);
  RELEASE(d->dd);
  d->serial++;
}

/* Releases the contents of a device. */
static void dev_free(rm_obj *o) {
  rm_dev *d = (rm_dev *)o;
  if (d->hdr.rm)
    rm_list_remove(&d->hdr.rm->devices, rm_list_find(&d->hdr.rm->devices, d), 0);
  dev_close(d);
  rm_list_clear(&d->viewports, 0);
  rm_cb_free(&d->update_cbs);
}

/* Makes a device without a surface. */
rm_dev *rm_dev_new(rm_d3drm *rm) {
  rm_dev *d = (rm_dev *)rm_obj_new(rm, RM_KIND_DEV, sizeof(rm_dev), offsetof(rm_dev, if1),
                                   "Device", dev_free);
  if (!d)
    return NULL;
  d->quality = D3DRMRENDER_FLAT;
  d->tex_quality = D3DRMTEXTURE_NEAREST;
  d->dither = TRUE;
  d->shades = 32;
  d->buffers = 1;
  return d;
}

/* Releases the copies of the textures for a device. */
void rm_dev_drop_textures(rm_dev *dev) {
  rm_obj *o;
  if (!dev->hdr.rm)
    return;
  for (o = dev->hdr.rm->all; o; o = o->all_next)
    if (o->kind == RM_KIND_TEX)
      rm_tex_drop((rm_tex *)o, dev);
}

/* Makes a 16-bit Z-buffer for a surface and attaches it. */
static HRESULT make_zbuffer(rm_dev *d) {
  DDSURFACEDESC desc;
  DDSCAPS caps;
  LPDIRECTDRAWSURFACE z = NULL;
  caps.dwCaps = DDSCAPS_ZBUFFER;
  if (d->target->lpVtbl->GetAttachedSurface(d->target, &caps, &z) == DD_OK) {
    z->lpVtbl->Release(z);
    return D3DRM_OK;
  }
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_ZBUFFERBITDEPTH;
  desc.ddsCaps.dwCaps = DDSCAPS_ZBUFFER;
  desc.dwWidth = d->w;
  desc.dwHeight = d->h;
  desc.dwZBufferBitDepth = 16;
  if (d->dd->lpVtbl->CreateSurface(d->dd, &desc, &d->zbuf, NULL) != DD_OK)
    return D3DRMERR_BADDEVICE;
  if (d->target->lpVtbl->AddAttachedSurface(d->target, d->zbuf) != DD_OK)
    return D3DRMERR_BADDEVICE;
  return D3DRM_OK;
}

/* Reads the size of the target and adds the device to the list of the
 * Direct3DRM object. */
static HRESULT dev_ready(rm_dev *d) {
  DDSURFACEDESC desc;
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  if (d->target->lpVtbl->GetSurfaceDesc(d->target, &desc) != DD_OK)
    return D3DRMERR_BADDEVICE;
  d->w = desc.dwWidth;
  d->h = desc.dwHeight;
  if (d->hdr.rm && rm_list_add(&d->hdr.rm->devices, d, 0))
    return D3DRMERR_BADALLOC;
  return D3DRM_OK;
}

/* Makes the Direct3D device of a device with a DirectDraw object and a
 * target. */
static HRESULT dev_open(rm_dev *d, LPGUID guid) {
  HRESULT hr;
  if (dev_ready(d) != D3DRM_OK)
    return D3DRMERR_BADDEVICE;
  if (d->dd->lpVtbl->QueryInterface(d->dd, &IID_IDirect3D2, (void **)&d->d3d) != DD_OK)
    return D3DRMERR_BADDEVICE;
  hr = make_zbuffer(d);
  if (hr != D3DRM_OK)
    return hr;
  if (d->d3d->lpVtbl->CreateDevice(d->d3d, guid ? guid : &IID_IDirect3DHALDevice, d->target,
                                   &d->d3ddev) != D3D_OK)
    return D3DRMERR_BADDEVICE;
  return D3DRM_OK;
}

/* IDirect3DRMDevice::InitFromSurface. */
HRESULT rm_dev_InitFromSurface(rm_dev *d, LPGUID guid, LPDIRECTDRAW dd, LPDIRECTDRAWSURFACE s) {
  HRESULT hr;
  if (!dd || !s)
    return D3DRMERR_BADVALUE;
  if (d->d3ddev)
    return D3DRMERR_BADOBJECT;
  dd->lpVtbl->AddRef(dd);
  s->lpVtbl->AddRef(s);
  d->dd = dd;
  d->target = s;
  hr = dev_open(d, guid);
  if (hr != D3DRM_OK)
    dev_close(d);
  return hr;
}

/* Takes the DirectDraw object and the target of a Direct3D device. */
static HRESULT dev_from_d3d(rm_dev *d) {
  LPDIRECTDRAWSURFACE2 s2 = NULL;
  void *dd = NULL;
  HRESULT hr;
  if (d->d3ddev->lpVtbl->GetRenderTarget(d->d3ddev, &d->target) != D3D_OK || !d->target)
    return D3DRMERR_BADDEVICE;
  if (d->target->lpVtbl->QueryInterface(d->target, &IID_IDirectDrawSurface2, (void **)&s2) !=
      DD_OK)
    return D3DRMERR_BADDEVICE;
  hr = s2->lpVtbl->GetDDInterface(s2, &dd);
  s2->lpVtbl->Release(s2);
  if (hr != DD_OK || !dd)
    return D3DRMERR_BADDEVICE;
  d->dd = (LPDIRECTDRAW)dd;
  return dev_ready(d);
}

/* IDirect3DRMDevice::InitFromD3D. */
HRESULT rm_dev_InitFromD3D(rm_dev *d, LPDIRECT3D d3d, LPDIRECT3DDEVICE dev) {
  HRESULT hr;
  if (!d3d || !dev)
    return D3DRMERR_BADVALUE;
  if (d->d3ddev)
    return D3DRMERR_BADOBJECT;
  if (d3d->lpVtbl->QueryInterface(d3d, &IID_IDirect3D2, (void **)&d->d3d) != D3D_OK ||
      dev->lpVtbl->QueryInterface(dev, &IID_IDirect3DDevice2, (void **)&d->d3ddev) != D3D_OK) {
    dev_close(d);
    return D3DRMERR_BADDEVICE;
  }
  hr = dev_from_d3d(d);
  if (hr != D3DRM_OK)
    dev_close(d);
  return hr;
}

/* IDirect3DRMDevice2::InitFromD3D2. */
HRESULT rm_dev_InitFromD3D2(rm_dev *d, LPDIRECT3D2 d3d, LPDIRECT3DDEVICE2 dev) {
  HRESULT hr;
  if (!d3d || !dev)
    return D3DRMERR_BADVALUE;
  if (d->d3ddev)
    return D3DRMERR_BADOBJECT;
  d3d->lpVtbl->AddRef(d3d);
  dev->lpVtbl->AddRef(dev);
  d->d3d = d3d;
  d->d3ddev = dev;
  hr = dev_from_d3d(d);
  if (hr != D3DRM_OK)
    dev_close(d);
  return hr;
}

/* IDirect3DRMDevice::InitFromClipper: the device draws to a surface of
 * its own, and Update copies it to the window. */
HRESULT rm_dev_InitFromClipper(rm_dev *d, LPDIRECTDRAWCLIPPER clip, LPGUID guid, int w, int h) {
  DDSURFACEDESC desc;
  HWND hwnd = NULL;
  HRESULT hr;
  if (!clip)
    return D3DRMERR_BADVALUE;
  if (d->d3ddev)
    return D3DRMERR_BADOBJECT;
  if (w <= 0 || h <= 0 || w > 4096 || h > 4096)
    return D3DRMERR_BADVALUE;
  clip->lpVtbl->AddRef(clip);
  d->clipper = clip;
  clip->lpVtbl->GetHWnd(clip, &hwnd);
  hr = DirectDrawCreate(NULL, &d->dd, NULL);
  if (hr != DD_OK)
    goto fail;
  if (d->dd->lpVtbl->SetCooperativeLevel(d->dd, hwnd, DDSCL_NORMAL) != DD_OK)
    goto fail;
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS;
  desc.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
  if (d->dd->lpVtbl->CreateSurface(d->dd, &desc, &d->primary, NULL) != DD_OK)
    goto fail;
  d->primary->lpVtbl->SetClipper(d->primary, clip);
  memset(&desc, 0, sizeof(desc));
  desc.dwSize = sizeof(desc);
  desc.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
  desc.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE;
  desc.dwWidth = (DWORD)w;
  desc.dwHeight = (DWORD)h;
  if (d->dd->lpVtbl->CreateSurface(d->dd, &desc, &d->target, NULL) != DD_OK)
    goto fail;
  hr = dev_open(d, guid);
  if (hr == D3DRM_OK)
    return D3DRM_OK;
fail:
  dev_close(d);
  return D3DRMERR_BADDEVICE;
}

/* IDirect3DRMDevice::Init: a device without a surface. The original
 * library does not implement this method on Windows, and this library
 * does the same. */
HRESULT rm_dev_Init(rm_dev *d, ULONG w, ULONG h) {
  (void)d;
  (void)w;
  (void)h;
  return E_NOTIMPL;
}

/* Makes a copy of a device (Clone). The copy of a device from a
 * clipper draws to a new surface for the same clipper. The copy of
 * another device uses the same Direct3D device. The copy has the same
 * settings, and no viewports. Gives NULL on an error. */
rm_dev *rm_dev_clone(rm_dev *d) {
  rm_dev *n = rm_dev_new(d->hdr.rm);
  HRESULT hr = D3DRM_OK;
  if (!n)
    return NULL;
  if (d->clipper)
    hr = rm_dev_InitFromClipper(n, d->clipper, NULL, (int)d->w, (int)d->h);
  else if (d->d3ddev)
    hr = rm_dev_InitFromD3D2(n, d->d3d, d->d3ddev);
  if (hr != D3DRM_OK) {
    rm_unref(n);
    return NULL;
  }
  n->quality = d->quality;
  n->tex_quality = d->tex_quality;
  n->dither = d->dither;
  n->shades = d->shades;
  n->buffers = d->buffers;
  n->render_mode = d->render_mode;
  n->wire_options = d->wire_options;
  return n;
}

/* Copies the surface of a device from a clipper to its window. */
static void present(rm_dev *d) {
  if (d->primary && d->target)
    d->primary->lpVtbl->Blt(d->primary, NULL, d->target, NULL, DDBLT_WAIT, NULL);
}

/* IDirect3DRMDevice::Update: shows the drawing and calls the update
 * callbacks. */
HRESULT rm_dev_Update(rm_dev *d) {
  rm_cb *c, *next;
  D3DRECT r;
  present(d);
  r.x1 = 0;
  r.y1 = 0;
  r.x2 = (LONG)d->w;
  r.y2 = (LONG)d->h;
  d->hdr.refs++;
  for (c = d->update_cbs; c; c = next) {
    next = c->next;
    if (c->order)
      ((D3DRMDEVICE3UPDATECALLBACK)c->fn)(&d->if3, c->arg, 1, &r);
    else
      ((D3DRMUPDATECALLBACK)c->fn)(&d->if1, c->arg, 1, &r);
  }
  rm_obj_Release(&d->hdr);
  return D3DRM_OK;
}

/* IDirect3DRMDevice::AddUpdateCallback. */
HRESULT rm_dev_AddUpdateCallback(rm_dev *d, D3DRMUPDATECALLBACK cb, LPVOID arg) {
  if (!cb)
    return D3DRMERR_BADVALUE;
  return rm_cb_add(&d->update_cbs, (void (*)(void))cb, arg, 0) ? D3DRMERR_BADALLOC : D3DRM_OK;
}

/* IDirect3DRMDevice3::AddUpdateCallback. */
HRESULT rm_dev_AddUpdateCallback3(rm_dev *d, D3DRMDEVICE3UPDATECALLBACK cb, LPVOID arg) {
  if (!cb)
    return D3DRMERR_BADVALUE;
  return rm_cb_add(&d->update_cbs, (void (*)(void))cb, arg, 1) ? D3DRMERR_BADALLOC : D3DRM_OK;
}

/* IDirect3DRMDevice::DeleteUpdateCallback. */
HRESULT rm_dev_DeleteUpdateCallback(rm_dev *d, D3DRMUPDATECALLBACK cb, LPVOID arg) {
  rm_cb_del(&d->update_cbs, (void (*)(void))cb, arg);
  return D3DRM_OK;
}

/* IDirect3DRMDevice3::DeleteUpdateCallback. */
HRESULT rm_dev_DeleteUpdateCallback3(rm_dev *d, D3DRMDEVICE3UPDATECALLBACK cb, LPVOID arg) {
  rm_cb_del(&d->update_cbs, (void (*)(void))cb, arg);
  return D3DRM_OK;
}

/* IDirect3DRMWinDevice::HandlePaint: copies the drawing to the window
 * again. */
HRESULT rm_dev_HandlePaint(rm_dev *d, HDC dc) {
  (void)dc;
  present(d);
  return D3DRM_OK;
}

/* IDirect3DRMWinDevice::HandleActivate. */
HRESULT rm_dev_HandleActivate(rm_dev *d, WORD wparam) {
  (void)d;
  (void)wparam;
  return D3DRM_OK;
}

/* IDirect3DRMDevice::GetDirect3DDevice. */
HRESULT rm_dev_GetDirect3DDevice(rm_dev *d, LPDIRECT3DDEVICE FAR *out) {
  if (!out)
    return D3DRMERR_BADVALUE;
  *out = NULL;
  if (!d->d3ddev)
    return D3DRMERR_BADOBJECT;
  return d->d3ddev->lpVtbl->QueryInterface(d->d3ddev, &IID_IDirect3DDevice, (void **)out);
}

/* IDirect3DRMDevice2::GetDirect3DDevice2. */
HRESULT rm_dev_GetDirect3DDevice2(rm_dev *d, LPDIRECT3DDEVICE2 FAR *out) {
  if (!out)
    return D3DRMERR_BADVALUE;
  *out = d->d3ddev;
  if (!d->d3ddev)
    return D3DRMERR_BADOBJECT;
  d->d3ddev->lpVtbl->AddRef(d->d3ddev);
  return D3DRM_OK;
}

/* IDirect3DRMDevice::GetViewports. */
HRESULT rm_dev_GetViewports(rm_dev *d, rm_array **out) {
  *out = rm_array_new(RM_ARR_VIEWPORT, &d->viewports);
  return *out ? D3DRM_OK : D3DRMERR_BADALLOC;
}

/* IDirect3DRMDevice::GetWidth. */
DWORD rm_dev_GetWidth(rm_dev *d) {
  return d->w;
}

/* IDirect3DRMDevice::GetHeight. */
DWORD rm_dev_GetHeight(rm_dev *d) {
  return d->h;
}

/* IDirect3DRMDevice::GetColorModel: the library draws in RGB. */
D3DCOLORMODEL rm_dev_GetColorModel(rm_dev *d) {
  (void)d;
  return D3DCOLOR_RGB;
}

/* IDirect3DRMDevice::SetQuality. */
HRESULT rm_dev_SetQuality(rm_dev *d, D3DRMRENDERQUALITY q) {
  d->quality = q;
  return D3DRM_OK;
}

/* IDirect3DRMDevice::GetQuality. */
D3DRMRENDERQUALITY rm_dev_GetQuality(rm_dev *d) {
  return d->quality;
}

/* IDirect3DRMDevice::SetTextureQuality. */
HRESULT rm_dev_SetTextureQuality(rm_dev *d, D3DRMTEXTUREQUALITY q) {
  if ((unsigned)q > D3DRMTEXTURE_LINEARMIPLINEAR)
    return D3DRMERR_BADVALUE;
  d->tex_quality = q;
  return D3DRM_OK;
}

/* IDirect3DRMDevice::GetTextureQuality. */
D3DRMTEXTUREQUALITY rm_dev_GetTextureQuality(rm_dev *d) {
  return d->tex_quality;
}

/* IDirect3DRMDevice::SetDither. */
HRESULT rm_dev_SetDither(rm_dev *d, BOOL on) {
  d->dither = on;
  return D3DRM_OK;
}

/* IDirect3DRMDevice::GetDither. */
BOOL rm_dev_GetDither(rm_dev *d) {
  return d->dither;
}

/* IDirect3DRMDevice::SetShades. */
HRESULT rm_dev_SetShades(rm_dev *d, DWORD n) {
  d->shades = n;
  return D3DRM_OK;
}

/* IDirect3DRMDevice::GetShades. */
DWORD rm_dev_GetShades(rm_dev *d) {
  return d->shades;
}

/* IDirect3DRMDevice::SetBufferCount. */
HRESULT rm_dev_SetBufferCount(rm_dev *d, DWORD n) {
  if (n < 1 || n > 3)
    return D3DRMERR_BADVALUE;
  d->buffers = n;
  return D3DRM_OK;
}

/* IDirect3DRMDevice::GetBufferCount. */
DWORD rm_dev_GetBufferCount(rm_dev *d) {
  return d->buffers;
}

/* IDirect3DRMDevice2::SetRenderMode. */
HRESULT rm_dev_SetRenderMode(rm_dev *d, DWORD mode) {
  d->render_mode = mode;
  return D3DRM_OK;
}

/* IDirect3DRMDevice2::GetRenderMode. */
DWORD rm_dev_GetRenderMode(rm_dev *d) {
  return d->render_mode;
}

/* IDirect3DRMDevice::GetWireframeOptions. */
DWORD rm_dev_GetWireframeOptions(rm_dev *d) {
  return d->wire_options;
}

/* IDirect3DRMDevice::GetTrianglesDrawn. */
DWORD rm_dev_GetTrianglesDrawn(rm_dev *d) {
  return d->triangles;
}

/* IDirect3DRMDevice3::FindPreferredTextureFormat: 32-bit ARGB. */
HRESULT rm_dev_FindPreferredTextureFormat(rm_dev *d, DWORD depths, DWORD flags,
                                          LPDDPIXELFORMAT pf) {
  (void)d;
  (void)depths;
  if (!pf)
    return D3DRMERR_BADVALUE;
  if (flags & D3DRMFPTF_PALETTIZED)
    return D3DRMERR_TEXTUREFORMATNOTFOUND;
  memset(pf, 0, sizeof(*pf));
  pf->dwSize = sizeof(*pf);
  pf->dwFlags = DDPF_RGB;
  pf->dwRGBBitCount = 32;
  pf->dwRBitMask = 0xFF0000UL;
  pf->dwGBitMask = 0xFF00UL;
  pf->dwBBitMask = 0xFFUL;
  if (!(flags & D3DRMFPTF_NOALPHA)) {
    pf->dwFlags |= DDPF_ALPHAPIXELS;
    pf->dwRGBAlphaBitMask = 0xFF000000UL;
  }
  return D3DRM_OK;
}

/* IDirect3DRMDevice3::RenderStateChange: sets a render state of the
 * Direct3D device. */
HRESULT rm_dev_RenderStateChange(rm_dev *d, D3DRENDERSTATETYPE s, DWORD v, DWORD flags) {
  (void)flags;
  if (!d->d3ddev)
    return D3DRMERR_BADOBJECT;
  return d->d3ddev->lpVtbl->SetRenderState(d->d3ddev, s, v) == D3D_OK ? D3DRM_OK
                                                                       : D3DRMERR_BADVALUE;
}

/* IDirect3DRMDevice3::LightStateChange: sets a light state of the
 * Direct3D device. */
HRESULT rm_dev_LightStateChange(rm_dev *d, D3DLIGHTSTATETYPE s, DWORD v, DWORD flags) {
  (void)flags;
  if (!d->d3ddev)
    return D3DRMERR_BADOBJECT;
  return d->d3ddev->lpVtbl->SetLightState(d->d3ddev, s, v) == D3D_OK ? D3DRM_OK
                                                                     : D3DRMERR_BADVALUE;
}

/* IDirect3DRMDevice3::SetStateChangeOptions. */
HRESULT rm_dev_SetStateChangeOptions(rm_dev *d, DWORD type, DWORD state, DWORD flags) {
  (void)d;
  (void)type;
  (void)state;
  (void)flags;
  return D3DRM_OK;
}

/* IDirect3DRMDevice3::GetStateChangeOptions. */
HRESULT rm_dev_GetStateChangeOptions(rm_dev *d, DWORD type, DWORD state, LPDWORD flags) {
  (void)d;
  (void)type;
  (void)state;
  if (!flags)
    return D3DRMERR_BADVALUE;
  *flags = 0;
  return D3DRM_OK;
}
