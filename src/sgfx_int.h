/* sgfx_int.h - the internal interface of softgfx: pixel formats, blits,
 * palettes and the display back ends.
 *
 * This header does not include sgfx_win.h on systems other than
 * Windows, so that a back end can include the headers of its window
 * system (Carbon, X11) without a conflict of names.
 *
 * Part of clang-retro softgfx.
 * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
 */
#ifndef SGFX_INT_H
#define SGFX_INT_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) || defined(_WINDOWS) || defined(__WINDOWS__)
#ifndef SGFX_WINDOWS
#define SGFX_WINDOWS 1
#endif
#include <windows.h>
typedef HWND sgfx_hwnd;
#else
typedef struct sgfx_window *sgfx_hwnd;
#endif

/* Win16 has no huge model: a bitmap is at most 64 KiB. */
#if defined(_WINDOWS) && !defined(_WIN32)
#define SGFX_MAX_BITMAP 65535L
#else
#define SGFX_MAX_BITMAP 0x7FFFFFFFL
#endif

/* Pixel memory. On Win16 a block can be up to 64 KiB (malloc stops at
 * 32 KiB there). sgfx_big_alloc gives zeroed memory. */
void *sgfx_big_alloc(long size);
void sgfx_big_free(void *p);

/* The special keys (as in softgfx.h). */
#define SGFX_KEY_ESCAPE 27
#define SGFX_KEY_ENTER 13
#define SGFX_KEY_LEFT 0x101
#define SGFX_KEY_RIGHT 0x102
#define SGFX_KEY_UP 0x103
#define SGFX_KEY_DOWN 0x104

/* A palette entry. */
typedef struct sgfx_rgb {
  uint8_t r, g, b, flags;
} sgfx_rgb;

/* A pixel format. bpp is 8 (indexed), 16, 24 or 32. The masks are 0
 * for 8 bits for each pixel. */
typedef struct sgfx_format {
  int bpp;
  uint32_t rmask, gmask, bmask;
} sgfx_format;

/* A rectangle: its top-left corner and its size. */
typedef struct sgfx_irect {
  int x, y, w, h;
} sgfx_irect;

/* A bitmap in memory. Row 0 is the top row. pal is the palette of an
 * 8-bit bitmap (256 entries) or NULL. */
typedef struct sgfx_bits {
  uint8_t *bits;
  long pitch;
  int width, height;
  sgfx_format fmt;
  const sgfx_rgb *pal;
} sgfx_bits;

/* Core functions (src/core). */

/* Gives the number of bytes of a pixel of format f. */
int sgfx_bytes_pp(const sgfx_format *f);

/* Sets f to the format of bpp bits for each pixel: 8 indexed, 16 as
 * 5-6-5, 24 and 32 as 8-8-8. */
void sgfx_format_default(sgfx_format *f, int bpp);

/* Gives 1 when a and b are the same format. */
int sgfx_format_equal(const sgfx_format *a, const sgfx_format *b);

/* Gives the pixel at (x, y) of b. */
uint32_t sgfx_get_pixel(const sgfx_bits *b, int x, int y);

/* Changes the pixel at (x, y) of b to v. */
void sgfx_put_pixel(const sgfx_bits *b, int x, int y, uint32_t v);

/* Gives the color of a pixel value of format f as 0x00RRGGBB. pal is
 * the palette of an 8-bit format. */
uint32_t sgfx_pixel_to_rgb(const sgfx_format *f, const sgfx_rgb *pal, uint32_t v);

/* Gives the pixel value of format f for the color 0x00RRGGBB. For an
 * 8-bit format, it gives the nearest entry of pal (or of the halftone
 * palette when pal is NULL). */
uint32_t sgfx_rgb_to_pixel(const sgfx_format *f, const sgfx_rgb *pal, uint32_t rgb);

/* Clips the rectangle r to the bitmap b. Gives 0 when nothing is left. */
int sgfx_clip_rect(const sgfx_bits *b, sgfx_irect *r);

/* Clips a copy of the rectangle sr of src to (dx, dy) of dst to the two
 * bitmaps. Gives 0 when nothing is left. */
int sgfx_clip_copy(const sgfx_bits *dst, int *dx, int *dy, const sgfx_bits *src, sgfx_irect *sr);

/* Sets each pixel of the rectangle r of b to v. Clips r to b. */
void sgfx_fill(const sgfx_bits *b, const sgfx_irect *r, uint32_t v);

/* Copies the rectangle sr of src to (dx, dy) of dst. The two bitmaps
 * have the same format. When keyed is not 0, the pixels of src with a
 * value from key_lo to key_hi are not copied. The rectangles can
 * overlap. Clips to the two bitmaps. */
void sgfx_copy(const sgfx_bits *dst, int dx, int dy, const sgfx_bits *src, const sgfx_irect *sr,
               int keyed, uint32_t key_lo, uint32_t key_hi);

/* Copies the rectangle sr of src to the rectangle dr of dst, with a
 * change of size (nearest pixel). The two bitmaps have the same format.
 * mirror bit 0 mirrors left to right, bit 1 mirrors up to down. keyed,
 * key_lo and key_hi are as for sgfx_copy. dr is clipped to dst; sr must
 * be in src. */
void sgfx_stretch(const sgfx_bits *dst, const sgfx_irect *dr, const sgfx_bits *src,
                  const sgfx_irect *sr, int mirror, int keyed, uint32_t key_lo, uint32_t key_hi);

/* The options of sgfx_blit. Set all fields to 0 for a plain copy. */
typedef struct sgfx_blit_fx {
  int mirror;               /* bit 0 mirrors left to right, bit 1 up to down */
  int src_key;              /* do not copy the source values src_lo to src_hi */
  uint32_t src_lo, src_hi;
  int dst_key;              /* write only on the destination values dst_lo to dst_hi */
  uint32_t dst_lo, dst_hi;
  uint32_t src_amask, dst_amask; /* the alpha bits of the formats, or 0 */
} sgfx_blit_fx;

/* Copies the rectangle sr of src to the rectangle dr of dst, with a
 * change of size (nearest pixel) and a change of format when the two
 * formats are different. fx gives the mirror and the color keys (it can
 * be NULL). The color keys use the values of each format. The two
 * bitmaps can be the same bitmap. dr is clipped to dst; sr must be in
 * src. */
void sgfx_blit(const sgfx_bits *dst, const sgfx_irect *dr, const sgfx_bits *src,
               const sgfx_irect *sr, const sgfx_blit_fx *fx);

/* Writes the rectangle sr of src, scaled to dw x dh pixels, to out as
 * pixels 0x00RRGGBB. out has dpitch pixels from one row to the next. */
void sgfx_scale_to_rgb(uint32_t *out, long dpitch, int dw, int dh, const sgfx_bits *src,
                       const sgfx_irect *sr);

/* Writes the halftone palette to pal (256 entries): the 20 static
 * colors at 0 to 9 and 246 to 255, a 6 x 6 x 6 color cube at 10 to 225
 * and a gray ramp at 226 to 245. */
void sgfx_halftone_palette(sgfx_rgb *pal);

/* Gives the index in the halftone palette of the cube color that is
 * nearest to (r, g, b), with an ordered dither of level 0 to 63
 * (32 is no dither offset). */
int sgfx_halftone_index(int r, int g, int b, int level);

/* Gives the dither level (0 to 63) of the pixel (x, y) for the dither
 * pattern type (0: dispersed 4 x 4, 1: dispersed 8 x 8, 2: clustered
 * 4 x 4). */
int sgfx_dither_level(int type, int x, int y);

/* Display back ends (src/platform). Each build has one back end. */

/* Makes a window of width x height client pixels, or sets the nearest
 * video mode. Gives NULL on failure. */
sgfx_hwnd sgfx_plat_create_window(const char *title, int width, int height);

/* Destroys a window of sgfx_plat_create_window. */
void sgfx_plat_destroy_window(sgfx_hwnd w);

/* Processes the events. Gives 0 when the window is closed. */
int sgfx_plat_pump(sgfx_hwnd w);

/* Gives the next key, or 0. */
int sgfx_plat_read_key(sgfx_hwnd w);

/* Gives the size of the client area of a window. */
void sgfx_plat_client_size(sgfx_hwnd w, int *width, int *height);

/* Shows the rectangle sr of src in the rectangle dr of the client area
 * of a window. Gives 1 on success. */
int sgfx_plat_present(sgfx_hwnd w, const sgfx_bits *src, const sgfx_irect *sr,
                      const sgfx_irect *dr);

/* Sets an exclusive display mode for a window: a video mode on DOS, a
 * client area of that size on a window system. Gives 1 on success. */
int sgfx_plat_set_mode(sgfx_hwnd w, int width, int height, int bpp);

/* Sets the display mode of the start again. */
void sgfx_plat_restore_mode(sgfx_hwnd w);

/* Calls cb for each display mode. Stops when cb gives 0. */
void sgfx_plat_enum_modes(int (*cb)(void *ctx, int width, int height, int bpp), void *ctx);

/* Gives the current display mode. */
void sgfx_plat_display_mode(int *width, int *height, int *bpp);

/* Waits for the start of the next vertical blank, or for about one
 * frame when the back end cannot know. */
void sgfx_plat_wait_vblank(void);

/* Gives a time in milliseconds. */
unsigned long sgfx_plat_ticks(void);

/* Gives the name of the back end. */
const char *sgfx_plat_name(void);

/* Gives the last frame of the window (memory back end only). */
int sgfx_plat_frame(sgfx_hwnd w, const uint32_t **pixels, int *width, int *height);

/* A GDI device context on a copy of a bitmap (src/core/bitsdc.c). */
typedef struct sgfx_bits_dc sgfx_bits_dc;

/* Opens a DC (*hdc) on a copy of the pixels of b. Gives NULL when the
 * system has no DC for bitmaps (Win32 only) or GDI cannot show the
 * format of b (16, 24 or 32 bits of RGB). */
sgfx_bits_dc *sgfx_bits_dc_open(const sgfx_bits *b, void **hdc);

/* Copies the pixels of the DC back to b (when b is not NULL) and
 * closes the DC. */
void sgfx_bits_dc_close(sgfx_bits_dc *dc, const sgfx_bits *b);

/* Work while a program waits (src/core/event.c). WaitForSingleObject
 * calls each idle function while it waits, for example to mix sound on
 * a system with no threads. */
void sgfx_idle_add(void (*fn)(void));
/* Removes an idle function. */
void sgfx_idle_remove(void (*fn)(void));
/* Calls each idle function one time. */
void sgfx_idle(void);

/* Input (src/core/input.c). The back ends send the changes of the
 * keyboard, the mouse and the joysticks to the input core. DirectInput
 * reads the state and receives each change. */

#define SGFX_MAX_JOY 4
#define SGFX_JOY_AXES 8
#define SGFX_JOY_BUTTONS 32
#define SGFX_JOY_POVS 4

/* A joystick: its name, the number of its objects and their state. An
 * axis is from -32768 to 32767. A POV is in hundredths of a degree
 * clockwise from north, or -1 at the center. A button is 0 or 0x80. */
typedef struct sgfx_joy {
  char name[64];
  int axes, buttons, povs;
  long axis[SGFX_JOY_AXES];
  long pov[SGFX_JOY_POVS];
  uint8_t button[SGFX_JOY_BUTTONS];
} sgfx_joy;

/* The kinds of input changes. */
#define SGFX_IN_KEY 0          /* index: the key code; value: 0x80 or 0 */
#define SGFX_IN_MOUSE_AXIS 1   /* index: 0 x, 1 y, 2 wheel; value: the movement */
#define SGFX_IN_MOUSE_BUTTON 2 /* index: the button; value: 0x80 or 0 */
#define SGFX_IN_JOY_AXIS 3     /* unit: the joystick; value: the position */
#define SGFX_IN_JOY_BUTTON 4   /* unit: the joystick; value: 0x80 or 0 */
#define SGFX_IN_JOY_POV 5      /* unit: the joystick; value: the direction */

/* A function that receives each input change. time is from
 * sgfx_plat_ticks. */
typedef void (*sgfx_input_fn)(void *ctx, int kind, int unit, int index, long value,
                              unsigned long time);

/* Starts the input devices of the back end (count of users). The first
 * call finds the joysticks. */
void sgfx_input_open(void);
/* Stops the input devices when the last user stops. */
void sgfx_input_close(void);
/* Sets the function that receives the input changes (NULL for none). */
void sgfx_input_listen(sgfx_input_fn fn, void *ctx);
/* Reads the input devices of the back end. w is the window of the
 * program, or NULL. */
void sgfx_input_poll(sgfx_hwnd w);
/* Gives the state of the 256 keys (0x80 when down). */
const uint8_t *sgfx_input_keys(void);
/* Gives the state of the 8 mouse buttons (0x80 when down). */
const uint8_t *sgfx_input_mouse_buttons(void);
/* Gives joystick j, or NULL when it is not attached. */
const sgfx_joy *sgfx_input_joy(int j);
/* Sets all keys and buttons to up and removes the joysticks. */
void sgfx_input_reset(void);

/* The back ends call these functions for each change. */

/* Key code (a DIK_ value) goes down (down = 1) or up (down = 0). */
void sgfx_input_key(int code, int down);
/* The mouse moved by (dx, dy) and its wheel by dz. */
void sgfx_input_mouse_move(long dx, long dy, long dz);
/* Mouse button b (0 left, 1 right, 2 middle) goes down or up. */
void sgfx_input_mouse_button(int b, int down);
/* Joystick j is attached with the given objects. */
void sgfx_input_joy_attach(int j, const char *name, int axes, int buttons, int povs);
/* Axis a of joystick j has the position v (-32768 to 32767). */
void sgfx_input_joy_axis(int j, int a, long v);
/* Button b of joystick j goes down or up. */
void sgfx_input_joy_button(int j, int b, int down);
/* POV p of joystick j has the direction v (or -1). */
void sgfx_input_joy_pov(int j, int p, long v);

/* The input part of each back end. */

/* Starts the input devices: finds the joysticks, sets interrupt
 * handlers. */
void sgfx_plat_input_open(void);
/* Stops the input devices. */
void sgfx_plat_input_close(void);
/* Reads the input devices and sends the changes to the input core. */
void sgfx_plat_input_poll(sgfx_hwnd w);

/* Sound output (src/platform/sound_*.c). The device plays interleaved
 * PCM frames: 16-bit signed samples in the byte order of the machine,
 * or 8-bit unsigned samples. DirectSound mixes the sound and writes it
 * to the device. */
typedef struct sgfx_audio_fmt {
  long rate;    /* frames for each second */
  int bits;     /* 8 or 16 */
  int channels; /* 1 or 2 */
} sgfx_audio_fmt;

/* Opens the sound device with the format fmt. The back end can change
 * fmt to the nearest format that the device supports. Gives 1 on
 * success, 0 when there is no device. */
int sgfx_plat_audio_open(sgfx_audio_fmt *fmt);
/* Stops and closes the sound device. */
void sgfx_plat_audio_close(void);
/* Gives the number of frames that the device accepts now. */
long sgfx_plat_audio_space(void);
/* Gives the number of frames that the device has and did not play. */
long sgfx_plat_audio_queued(void);
/* Writes frames to the device. frames is not more than the space. */
void sgfx_plat_audio_write(const void *data, long frames);
/* Gives the name of the sound device. */
const char *sgfx_plat_audio_name(void);

/* Sound input (src/platform/sound_*.c), for DirectSoundCapture. The
 * device records interleaved PCM frames in the same formats as the
 * output. */
/* Opens the input device with the format fmt. The back end can change
 * fmt to the nearest format that the device supports. Gives 1 on
 * success, 0 when there is no input device. */
int sgfx_plat_capture_open(sgfx_audio_fmt *fmt);
/* Stops and closes the input device. */
void sgfx_plat_capture_close(void);
/* Copies to data at most max frames that the device recorded and did
 * not give before. Gives the number of frames. */
long sgfx_plat_capture_read(void *data, long max);
/* Gives the name of the input device, or NULL when the back end has no
 * input device. */
const char *sgfx_plat_capture_name(void);

/* The test input device of the memory back end: with fail set, the
 * device does not open. */
void sgfx_mem_capture_config(int fail);
/* Gives frames to the test input device (in the format that it opened
 * with). The device keeps them until DirectSound reads them. */
void sgfx_mem_capture_feed(const void *data, long frames);

/* The test device of the memory back end. capacity is the number of
 * frames that the device holds; with fail set, the device does not
 * open. */
void sgfx_mem_audio_config(long capacity, int fail);
/* The device plays frames (they leave the queue). */
void sgfx_mem_audio_play(long frames);
/* Gives the frames that were written since the last clear, and their
 * number in *frames. */
const void *sgfx_mem_audio_data(long *frames);
/* Removes the written frames. */
void sgfx_mem_audio_clear(void);

#ifndef SGFX_WINDOWS
/* The GDI subset of softgfx (minigdi.c) sets this function when a
 * program makes a DC. For a window DC it gives the window in *hwnd and
 * gives 1; for a memory DC that holds a bitmap it gives the pixels in
 * *bits and gives 2. It gives 0 for other DCs. The DC render target of
 * Direct2D uses it. */
extern int (*sgfx_dc_info)(void *hdc, sgfx_hwnd *hwnd, sgfx_bits *bits);
#endif

#ifdef SGFX_WINDOWS
/* Shows the rectangle sr of src in the rectangle dr of the DC hdc (GDI
 * back end only). Gives 1 on success. */
int sgfx_gdi_present_dc(HDC hdc, const sgfx_bits *src, const sgfx_irect *sr,
                        const sgfx_irect *dr);
#endif

#endif /* SGFX_INT_H */
