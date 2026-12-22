/* action.c - the action mapping of DirectInput 8 in softgfx.
 *
 * A program gives its actions in a DIACTIONFORMAT. BuildActionMap
 * selects a device object for each action from its semantic, and
 * SetActionMap makes a data format with action i at offset i * 4.
 * GetDeviceData then gives the uAppData of the action in each item.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include <stdlib.h>
#include <string.h>

#include "dinput_int.h"

/* The genres of the semantics of one device. */
#define GENRE_KEYBOARD 0x81
#define GENRE_MOUSE 0x82

/* Gives 1 when the action format has the correct sizes. */
static int format_ok(LPCDIACTIONFORMATA af) {
  return af && af->dwSize == sizeof(DIACTIONFORMATA) && af->dwActionSize == sizeof(DIACTIONA) &&
         (af->rgoAction || !af->dwNumActions);
}

/* Gives 1 when the action has an object of the device d. */
static int mapped_here(const di_device *d, const DIACTIONA *a) {
  return a->dwHow != DIAH_UNMAPPED && !(a->dwHow & DIAH_ERROR) &&
         di_guid_equal(&a->guidInstance, &d->guid);
}

/* Gives the DIDFT_ types of the objects that a semantic type selects. */
static DWORD types_of(DWORD sem) {
  switch (DISEM_TYPE_GET(sem)) {
  case DISEM_TYPE_AXIS:
    return DIDFT_AXIS;
  case DISEM_TYPE_BUTTON:
    return DIDFT_BUTTON;
  case DISEM_TYPE_POV:
    return DIDFT_POV;
  default:
    return 0;
  }
}

/* Gives the type GUID of the axis that a DISEM_HINT_ value prefers, or
 * NULL. */
static const GUID *hint_guid(DWORD hint) {
  static const GUID *const guids[] = {NULL,       &GUID_XAxis,  &GUID_YAxis,  &GUID_ZAxis,
                                      &GUID_RxAxis, &GUID_RyAxis, &GUID_RzAxis, &GUID_Slider};
  return hint < sizeof(guids) / sizeof(guids[0]) ? guids[hint] : NULL;
}

/* Gives the number of the object of d for the semantic sem, or -1.
 * used marks the objects that have an action. A key or a mouse
 * semantic selects one object. A genre semantic selects a free object
 * of its type on the mouse or on a joystick: for an axis, the axis of
 * its hint when that axis is free, else the first free axis. */
static int object_for(di_device *d, DWORD sem, const char *used) {
  DWORD genre = DISEM_GENRE_GET(sem), types = types_of(sem), index = DISEM_INDEX_GET(sem);
  int i;
  if (!types)
    return -1;
  if (genre == GENRE_KEYBOARD || genre == GENRE_MOUSE) {
    if (d->type != (genre == GENRE_KEYBOARD ? DIDEVTYPE_KEYBOARD : DIDEVTYPE_MOUSE))
      return -1;
    for (i = 0; i < d->nobjs; i++) {
      const di_obj *o = &d->objs[i];
      DWORD at = genre == GENRE_KEYBOARD ? (DWORD)o->index : o->native;
      if (!used[i] && (o->type & types) && at == index)
        return i;
    }
    return -1;
  }
  /* The keyboard has no default keys for the actions of a genre. */
  if (d->type == DIDEVTYPE_KEYBOARD)
    return -1;
  if (types == DIDFT_AXIS) {
    const GUID *want = hint_guid(DISEM_HINT_GET(sem));
    for (i = 0; want && i < d->nobjs; i++)
      if (!used[i] && (d->objs[i].type & DIDFT_AXIS) && di_guid_equal(d->objs[i].guid, want))
        return i;
  }
  for (i = 0; i < d->nobjs; i++)
    if (!used[i] && (d->objs[i].type & types))
      return i;
  return -1;
}

/* Gives the object number of the object ID id, or -1. */
static int object_of_id(di_device *d, DWORD id) {
  di_obj *o = di_device_find_obj(d, id, DIPH_BYID);
  return o ? (int)(o - d->objs) : -1;
}

/* Gives 1 when the action has an object of a device. */
static int mapped_any(const DIACTIONA *a) {
  return a->dwHow != DIAH_UNMAPPED && !(a->dwHow & DIAH_ERROR);
}

/* Selects an object of d for each action of af. An action that the
 * program mapped (DIA_APPMAPPED) keeps its object, and with
 * DIDBAM_PRESERVE all mapped actions keep their objects. The other
 * actions get an object of d from their semantic when d has one; when
 * d has none, an object of another device stays. Gives DI_OK when one
 * action or more has an object of d, DI_NOEFFECT when none has. */
HRESULT di_build_action_map(di_device *d, LPDIACTIONFORMATA af, LPCSTR user, DWORD flags) {
  char *used, *cand;
  DWORD k;
  int pass, mapped = 0;
  (void)user;
  if (!format_ok(af))
    return DIERR_INVALIDPARAM;
  if (flags & ~(DWORD)(DIDBAM_PRESERVE | DIDBAM_INITIALIZE | DIDBAM_HWDEFAULTS))
    return DIERR_INVALIDPARAM;
  used = (char *)calloc((size_t)(d->nobjs ? d->nobjs : 1), 1);
  cand = (char *)calloc(af->dwNumActions ? af->dwNumActions : 1, 1);
  if (!used || !cand) {
    free(used);
    free(cand);
    return DIERR_OUTOFMEMORY;
  }
  /* First the actions that keep their object. */
  for (k = 0; k < af->dwNumActions; k++) {
    DIACTIONA *a = &af->rgoAction[k];
    int keep = (a->dwFlags & DIA_APPMAPPED) && !(flags & DIDBAM_INITIALIZE);
    if (a->dwFlags & DIA_APPNOMAP)
      continue;
    if ((flags & DIDBAM_PRESERVE) && mapped_any(a))
      keep = 1;
    if (!keep && (a->dwFlags & DIA_APPMAPPED))
      a->dwHow = DIAH_UNMAPPED; /* DIDBAM_INITIALIZE */
    if (!di_guid_equal(&a->guidInstance, &d->guid)) {
      cand[k] = !keep;
      if (!mapped_any(a))
        a->dwHow = DIAH_UNMAPPED;
      continue;
    }
    if (keep) {
      int i = object_of_id(d, a->dwObjID);
      if (i < 0 || used[i]) {
        a->dwHow = DIAH_ERROR;
      } else {
        used[i] = 1;
        if (a->dwFlags & DIA_APPMAPPED)
          a->dwHow = DIAH_APPREQUESTED;
        mapped++;
      }
    } else {
      a->dwHow = DIAH_UNMAPPED;
      cand[k] = 1;
    }
  }
  /* Then the semantics: the priority 1 actions before the priority 2
   * actions. */
  for (pass = 0; pass < 2; pass++) {
    for (k = 0; k < af->dwNumActions; k++) {
      DIACTIONA *a = &af->rgoAction[k];
      int i;
      if (!cand[k] || (a->dwFlags & DIA_APPNOMAP))
        continue;
      if (((a->dwSemantic & DISEM_PRI_MASK) != 0) != pass)
        continue;
      i = object_for(d, a->dwSemantic, used);
      if (i < 0)
        continue;
      used[i] = 1;
      a->guidInstance = d->guid;
      a->dwObjID = d->objs[i].type;
      a->dwHow = DIAH_DEFAULT;
      mapped++;
    }
  }
  free(used);
  free(cand);
  return mapped ? DI_OK : DI_NOEFFECT;
}

/* Sets the data format of d from the actions of af that have an object
 * of d. Action k is at offset k * 4. Each buffered item gives the
 * uAppData of its action. */
HRESULT di_set_action_map(di_device *d, LPDIACTIONFORMATA af, LPCSTR user, DWORD flags) {
  DIOBJECTDATAFORMAT *odf;
  DIDATAFORMAT df;
  DWORD k, n = 0;
  HRESULT hr;
  int i;
  (void)user;
  if (!format_ok(af) || af->dwDataSize < af->dwNumActions * 4)
    return DIERR_INVALIDPARAM;
  if (flags & ~(DWORD)(DIDSAM_NOUSER | DIDSAM_FORCESAVE))
    return DIERR_INVALIDPARAM;
  if (d->acquired)
    return DIERR_ACQUIRED;
  odf = (DIOBJECTDATAFORMAT *)calloc(af->dwNumActions ? af->dwNumActions : 1, sizeof(*odf));
  if (!odf)
    return DIERR_OUTOFMEMORY;
  for (k = 0; k < af->dwNumActions; k++) {
    const DIACTIONA *a = &af->rgoAction[k];
    if (!mapped_here(d, a) || object_of_id(d, a->dwObjID) < 0)
      continue;
    odf[n].dwOfs = k * 4;
    /* A second action of one object is left out. */
    odf[n].dwType = a->dwObjID | DIDFT_OPTIONAL;
    n++;
  }
  df.dwSize = sizeof(df);
  df.dwObjSize = sizeof(DIOBJECTDATAFORMAT);
  df.dwFlags = d->type == DIDEVTYPE_MOUSE ? DIDF_RELAXIS : DIDF_ABSAXIS;
  df.dwDataSize = (af->dwDataSize + 3) & ~(DWORD)3;
  df.dwNumObjs = n;
  df.rgodf = odf;
  hr = di_device_set_format(d, &df);
  free(odf);
  if (hr != DI_OK)
    return hr;
  hr = di_device_set_buffer(d, af->dwBufferSize);
  if (hr != DI_OK)
    return hr;
  /* The application values and the ranges of the axes. */
  for (i = 0; i < d->nobjs; i++)
    d->objs[i].appdata = 0;
  for (k = 0; k < af->dwNumActions; k++) {
    const DIACTIONA *a = &af->rgoAction[k];
    di_obj *o;
    if (!mapped_here(d, a) || !(o = di_device_find_obj(d, a->dwObjID, DIPH_BYID)))
      continue;
    o->appdata = a->uAppData;
    if (d->type == DIDEVTYPE_JOYSTICK && o->kind == SGFX_IN_JOY_AXIS &&
        !(a->dwFlags & DIA_NORANGE) && af->lAxisMin < af->lAxisMax) {
      d->axis[o->index].min = af->lAxisMin;
      d->axis[o->index].max = af->lAxisMax;
    }
  }
  return DI_OK;
}

/* Gives the number of images of the device: softgfx has none. Fills the
 * object counts of the header. */
HRESULT di_get_image_info(di_device *d, LPDIDEVICEIMAGEINFOHEADERA h) {
  int i;
  if (!h || h->dwSize != sizeof(*h) || h->dwSizeImageInfo != sizeof(DIDEVICEIMAGEINFOA))
    return DIERR_INVALIDPARAM;
  h->dwcViews = h->dwcButtons = h->dwcAxes = h->dwcPOVs = 0;
  h->dwBufferUsed = 0;
  for (i = 0; i < d->nobjs; i++) {
    DWORD t = d->objs[i].type;
    if (t & DIDFT_AXIS)
      h->dwcAxes++;
    else if (t & DIDFT_BUTTON)
      h->dwcButtons++;
    else if (t & DIDFT_POV)
      h->dwcPOVs++;
  }
  return DI_OK;
}

/* Gives the DIEDBS_ flags of a device for the actions of af: a copy of
 * the actions is mapped, so that af does not change. */
static DWORD semantic_flags(di_device *d, LPCDIACTIONFORMATA af) {
  DIACTIONFORMATA copy = *af;
  DWORD k, out = 0;
  if (!af->dwNumActions)
    return 0;
  copy.rgoAction = (LPDIACTIONA)malloc(af->dwNumActions * sizeof(DIACTIONA));
  if (!copy.rgoAction)
    return 0;
  memcpy(copy.rgoAction, af->rgoAction, af->dwNumActions * sizeof(DIACTIONA));
  di_build_action_map(d, &copy, NULL, DIDBAM_DEFAULT);
  for (k = 0; k < copy.dwNumActions; k++)
    if (mapped_here(d, &copy.rgoAction[k]))
      out |= (copy.rgoAction[k].dwSemantic & DISEM_PRI_MASK) ? DIEDBS_MAPPEDPRI2
                                                              : DIEDBS_MAPPEDPRI1;
  free(copy.rgoAction);
  return out;
}

/* Calls cb for each device, the joysticks first. The device given to cb
 * is released when cb returns; cb calls AddRef to keep it. */
HRESULT di_enum_by_semantics(di_object *di, LPCSTR user, LPDIACTIONFORMATA af,
                             LPDIENUMDEVICESBYSEMANTICSCBA cb, LPVOID ctx, DWORD flags) {
  int types[SGFX_MAX_JOY + 2], units[SGFX_MAX_JOY + 2];
  int n = 0, k, j;
  (void)user;
  if (!cb || !format_ok(af) || (flags & ~(DWORD)DIEDBSFL_VALID))
    return DIERR_INVALIDPARAM;
  /* No device has force feedback. */
  if (flags & DIEDBSFL_FORCEFEEDBACK)
    return DI_OK;
  sgfx_input_poll(0);
  for (j = 0; j < SGFX_MAX_JOY; j++)
    if (sgfx_input_joy(j)) {
      types[n] = DIDEVTYPE_JOYSTICK;
      units[n++] = j;
    }
  types[n] = DIDEVTYPE_KEYBOARD;
  units[n++] = 0;
  types[n] = DIDEVTYPE_MOUSE;
  units[n++] = 0;
  for (k = 0; k < n; k++) {
    DIDEVICEINSTANCEA info;
    di_device *d;
    BOOL more;
    DWORD f;
    HRESULT hr = di_device_create(di, types[k], units[k], &d);
    if (hr != DI_OK)
      return hr;
    di_device_info(types[k], units[k], di->version, &info, sizeof(info));
    f = semantic_flags(d, af);
    more = cb(&info, &d->iface8, f, (DWORD)(n - k - 1), ctx);
    d->iface8.lpVtbl->Release(&d->iface8);
    if (more == DIENUM_STOP)
      break;
  }
  return DI_OK;
}

/* softgfx has no dialog to configure the devices. Checks the
 * parameters and gives DI_OK. */
HRESULT di_configure_devices(di_object *di, LPDICONFIGUREDEVICESCALLBACK cb,
                             LPDICONFIGUREDEVICESPARAMSA params, DWORD flags, LPVOID ctx) {
  (void)di;
  (void)cb;
  (void)ctx;
  if (!params || params->dwSize != sizeof(*params) || (flags & ~(DWORD)DICD_EDIT))
    return DIERR_INVALIDPARAM;
  return DI_OK;
}
