/* fx.c - the effects of the DirectSound 8 buffers (SetFX).
 *
 * softgfx has no effects yet: SetFX gives DSFXR_UNKNOWN for each
 * effect and DSERR_FXUNAVAILABLE.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#include "dsound_int.h"

/* Sets the effects of b. count 0 removes all the effects. */
HRESULT ds_fx_set(ds_buffer *b, DWORD count, LPCDSEFFECTDESC desc, LPDWORD results) {
  DWORD i;
  if (!count) {
    ds_fx_free(b);
    return DS_OK;
  }
  for (i = 0; i < count; i++) {
    if (desc[i].dwSize != sizeof(DSEFFECTDESC))
      return DSERR_INVALIDPARAM;
    if (results)
      results[i] = DSFXR_UNKNOWN;
  }
  return DSERR_FXUNAVAILABLE;
}

/* Gives the interface of an effect. b has no effects. */
HRESULT ds_fx_object(ds_buffer *b, REFGUID cls, DWORD index, REFGUID iid, LPVOID FAR *out) {
  (void)b;
  (void)cls;
  (void)index;
  (void)iid;
  *out = NULL;
  return DSERR_OBJECTNOTFOUND;
}

/* Removes all the effects of b. */
void ds_fx_free(ds_buffer *b) {
  b->nfx = 0;
}
