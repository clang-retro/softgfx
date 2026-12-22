# Makefile - builds the softgfx libraries, the examples and the tests.
#
#   make                    builds the libraries in $(OUT)
#   make examples           builds the examples
#   make check              builds and runs the tests with the memory
#                           back end (no display is necessary)
#   make clean              removes $(OUT)
#
# Variables:
#   BACKEND   the display back end: x11 (default on Linux and Unix),
#             carbon (Mac OS X), gdi (Win16 and Win32), dos (32-bit DOS)
#             or memory (no display)
#   WING=0    does not build libsgfx-wing.a
#   DDRAW=0   does not build libsgfx-ddraw.a
#   DINPUT=0  does not build libsgfx-dinput.a (DirectInput)
#   DSOUND=0  does not build libsgfx-dsound.a (DirectSound)
#   DMUSIC=0  does not build libsgfx-dmusic.a (DirectMusic). The default
#             is the value of DSOUND: DirectMusic plays through it.
#   D3D=0     does not build libsgfx-d3d.a (Direct3D). D3D=1 is the
#             default when $(SOFTGL)/include/softgl.h is present.
#   GLIDE=0   does not build libsgfx-glide.a (Glide 2.x). The default is
#             the value of D3D: Glide also uses softgl.
#   DPLAY=0   does not build libsgfx-dplay.a (DirectPlay)
#             libsgfx-dvoice.a (DirectPlay Voice) needs DPLAY=1 and
#             DSOUND=1
#   D2D=0     does not build libsgfx-d2d.a (Direct2D). Direct2D needs
#             32 bits: use D2D=0 for Windows 3.x.
#   DPLAY_LIBS the system libraries of a DirectPlay program (for
#             example -lwsock32 on Win32)
#   SOFTGL    the softgl source tree (default ../softgl). Build softgl
#             first: its library is $(SOFTGL_LIB).
#   CC, AR, CFLAGS, LDFLAGS, LDLIBS, EXE, OUT
#
# Cross builds, for example:
#   make BACKEND=dos CC="clang --config=dos32.cfg" AR=llvm-ar EXE=.exe
#   make BACKEND=gdi CC="clang --config=win16.cfg -mcmodel=large" AR=llvm-ar EXE=.exe
#
# Part of clang-retro softgfx.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

CC ?= cc
AR ?= ar
CFLAGS ?= -O2
OUT ?= build
EXE ?=
WING ?= 1
DDRAW ?= 1
DINPUT ?= 1
DSOUND ?= 1
DMUSIC ?= $(DSOUND)
DPLAY ?= 1
D2D ?= 1
SOFTGL ?= ../softgl
SOFTGL_LIB ?= $(SOFTGL)/build/libsoftgl.a
D3D ?= $(if $(wildcard $(SOFTGL)/include/softgl.h),1,0)
GLIDE ?= $(D3D)

UNAME := $(shell uname -s 2>/dev/null)
ifeq ($(UNAME),Darwin)
BACKEND ?= carbon
else
BACKEND ?= x11
endif

SGFX_CFLAGS := -std=gnu99 -Wall -Wextra -Iinclude

ifeq ($(BACKEND),x11)
ifeq ($(UNAME),Linux)
BACKEND_LIBS ?= -lX11 -ldl
else
BACKEND_LIBS ?= -lX11
endif
endif
ifeq ($(BACKEND),carbon)
BACKEND_LIBS ?= -framework Carbon
endif
BACKEND_LIBS ?=

# The GDI layer of WinG: real GDI on Windows, the subset of softgfx on
# the other systems.
ifeq ($(BACKEND),gdi)
GDI_SRC := src/wing/wing_gdi.c
else
GDI_SRC := src/wing/minigdi.c
endif

CORE_SRCS := src/core/blit.c src/core/palette.c src/core/app.c src/core/alloc.c src/core/input.c \
  src/core/event.c src/core/bitsdc.c src/platform/$(BACKEND).c src/platform/sound_$(BACKEND).c
WING_SRCS := src/wing/wing.c $(GDI_SRC)
DDRAW_SRCS := src/ddraw/ddraw.c src/ddraw/surface.c src/ddraw/palette.c src/ddraw/guids.c
DINPUT_SRCS := src/dinput/dinput.c src/dinput/device.c src/dinput/action.c src/dinput/formats.c src/dinput/guids.c
DSOUND_SRCS := src/dsound/dsound.c src/dsound/buffer.c src/dsound/fx.c src/dsound/fxdsp.c src/dsound/ds3d.c src/dsound/mix.c src/dsound/capture.c src/dsound/guids.c
DMUSIC_SRCS := src/dmusic/dmusic.c src/dmusic/port.c src/dmusic/buffer.c src/dmusic/clock.c \
  src/dmusic/synth.c src/dmusic/dls.c src/dmusic/gmset.c src/dmusic/tables.c src/dmusic/guids.c \
  src/dmusic/riff.c src/dmusic/collection.c src/dmusic/instdl.c src/dmusic/smf.c \
  src/dmusic/segment.c src/dmusic/perf.c src/dmusic/loader.c
D3D_SRCS := src/d3d/d3d.c src/d3d/device.c src/d3d/viewport.c src/d3d/texture.c src/d3d/execute.c src/d3d/dx6.c src/d3d/dx7.c \
  src/d3d/vbuf.c src/d3d/guids.c src/d3d/core.c src/d3d/coreres.c src/d3d/shader.c src/d3d/glsl.c
D3D8_SRCS := src/d3d8/d3d8.c src/d3d8/device8.c src/d3d8/res8.c
D3D9_SRCS := src/d3d9/d3d9.c src/d3d9/device9.c src/d3d9/res9.c
D3DRM_SRCS := src/d3drm/d3drm.c src/d3drm/object.c src/d3drm/math.c src/d3drm/frame.c \
  src/d3drm/face.c src/d3drm/mb.c src/d3drm/mesh.c src/d3drm/light.c src/d3drm/texture.c \
  src/d3drm/device.c src/d3drm/viewport.c src/d3drm/render.c src/d3drm/xfile.c src/d3drm/xload.c \
  src/d3drm/xsave.c src/d3drm/anim.c \
  src/d3drm/deflate.c src/d3drm/pick.c src/d3drm/clone.c src/d3drm/uvis.c src/d3drm/shadow.c src/d3drm/clip.c src/d3drm/pmesh.c src/d3drm/ik.c src/d3drm/thunks.c src/d3drm/guids.c
GLIDE_SRCS := src/glide/glide.c src/glide/state.c src/glide/draw.c src/glide/texture.c src/glide/lfb.c \
  src/glide/gu.c
D2D_SRCS := src/d2d/math.c src/d2d/path.c src/d2d/raster.c src/d2d/stroke.c src/d2d/geometry.c \
  src/d2d/brush.c src/d2d/bitmap.c src/d2d/wic.c src/d2d/target.c src/d2d/present.c src/d2d/text.c \
  src/d2d/factory.c src/d2d/guids.c src/d2d/ttf.c src/d2d/dwfont.c src/d2d/dwcoll.c src/d2d/dwlayout.c \
  src/d2d/dwfactory.c src/wic/wicformat.c src/wic/wicsource.c src/wic/inflate.c src/wic/wicpng.c \
  src/wic/wicbmp.c src/wic/wicdecode.c src/wic/wicfactory.c src/wic/wicguids.c
DPLAY_SRCS := src/dplay/dplay.c src/dplay/session.c src/dplay/players.c src/dplay/msg.c \
  src/dplay/link.c src/dplay/sp_loop.c src/dplay/sp_udp.c src/dplay/ipnet.c src/dplay/pktdrv.c \
  src/dplay/lobby.c src/dplay/guids.c src/dplay/dp8addr.c src/dplay/dp8.c \
  src/dplay/dp8if.c src/dplay/dp8lobby.c
DVOICE_SRCS := src/dvoice/dvoice.c src/dvoice/dvcodec.c src/dvoice/dvclient.c src/dvoice/dvserver.c \
  src/dvoice/dvguids.c

# The libraries of a DirectPlay Voice program.
DVOICE_LINK = $(OUT)/libsgfx-dvoice.a $(OUT)/libsgfx-dplay.a $(OUT)/libsgfx-dsound.a $(OUT)/libsgfx.a

# The system libraries of a DirectPlay program.
DPLAY_LIBS ?=

# The libraries and the system libraries of a Direct3D program.
D3D_LINK = $(OUT)/libsgfx-d3d.a $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a $(SOFTGL_LIB)
D3D_LIBS ?= -lm

# The libraries of a Direct3D 8 program.
D3D8_LINK = $(OUT)/libsgfx-d3d8.a $(D3D_LINK)

# The libraries of a Direct3D 9 program.
D3D9_LINK = $(OUT)/libsgfx-d3d9.a $(D3D_LINK)

# The libraries of a Direct3D retained mode program.
D3DRM_LINK = $(OUT)/libsgfx-d3drm.a $(D3D_LINK)

# The libraries and the system libraries of a Direct2D program. On
# Windows, the system libraries are -lgdi32 -luser32.
D2D_LINK = $(OUT)/libsgfx-d2d.a $(OUT)/libsgfx.a
D2D_LIBS ?= -lm

# The libraries of a Glide program.
GLIDE_LINK = $(OUT)/libsgfx-glide.a $(OUT)/libsgfx.a $(SOFTGL_LIB)

LIBS := $(OUT)/libsgfx.a
ifeq ($(WING),1)
LIBS += $(OUT)/libsgfx-wing.a
endif
ifeq ($(DDRAW),1)
LIBS += $(OUT)/libsgfx-ddraw.a
endif
ifeq ($(DINPUT),1)
LIBS += $(OUT)/libsgfx-dinput.a
endif
ifeq ($(DSOUND),1)
LIBS += $(OUT)/libsgfx-dsound.a
endif
ifeq ($(DMUSIC),1)
LIBS += $(OUT)/libsgfx-dmusic.a
endif
ifeq ($(D3D),1)
LIBS += $(OUT)/libsgfx-d3d.a $(OUT)/libsgfx-d3drm.a $(OUT)/libsgfx-d3d8.a $(OUT)/libsgfx-d3d9.a
endif
ifeq ($(GLIDE),1)
LIBS += $(OUT)/libsgfx-glide.a
endif
ifeq ($(DPLAY),1)
LIBS += $(OUT)/libsgfx-dplay.a
endif
ifeq ($(DPLAY)$(DSOUND),11)
LIBS += $(OUT)/libsgfx-dvoice.a
endif
ifeq ($(D2D),1)
LIBS += $(OUT)/libsgfx-d2d.a
endif

EXAMPLES :=
ifeq ($(DDRAW),1)
EXAMPLES += $(OUT)/examples/ddplasma$(EXE)
endif
ifeq ($(WING),1)
EXAMPLES += $(OUT)/examples/wingdemo$(EXE)
endif
ifeq ($(DDRAW)$(DINPUT),11)
EXAMPLES += $(OUT)/examples/diinput$(EXE)
endif
ifeq ($(DDRAW)$(DSOUND),11)
EXAMPLES += $(OUT)/examples/dsplay$(EXE)
endif
ifeq ($(D3D),1)
EXAMPLES += $(OUT)/examples/d3dcube$(EXE) $(OUT)/examples/d3dexec$(EXE) $(OUT)/examples/d3dstage$(EXE) $(OUT)/examples/d3dtnl$(EXE)
EXAMPLES += $(OUT)/examples/rmscene$(EXE) $(OUT)/examples/d3d8cube$(EXE) $(OUT)/examples/d3d9cube$(EXE)
endif
ifeq ($(GLIDE),1)
EXAMPLES += $(OUT)/examples/grdemo$(EXE)
endif
ifeq ($(DPLAY),1)
EXAMPLES += $(OUT)/examples/dpchat$(EXE)
endif
ifeq ($(D2D),1)
EXAMPLES += $(OUT)/examples/d2ddemo$(EXE)
endif

HEADERS := $(wildcard include/*.h src/*.h src/*/*.h)

all: $(LIBS)

examples: $(EXAMPLES)

obj = $(patsubst %.c,$(OUT)/%.o,$(1))

$(OUT)/%.o: %.c $(HEADERS)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -c $< -o $@

$(OUT)/libsgfx.a: $(call obj,$(CORE_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-wing.a: $(call obj,$(WING_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-ddraw.a: $(call obj,$(DDRAW_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-dinput.a: $(call obj,$(DINPUT_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-dsound.a: $(call obj,$(DSOUND_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-dmusic.a: $(call obj,$(DMUSIC_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-dplay.a: $(call obj,$(DPLAY_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-dvoice.a: $(call obj,$(DVOICE_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/examples/dpchat$(EXE): examples/dpchat.c $(OUT)/libsgfx-dplay.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(OUT)/libsgfx-dplay.a $(OUT)/libsgfx.a $(LDFLAGS) \
	  $(BACKEND_LIBS) $(DPLAY_LIBS) $(LDLIBS) -o $@

$(OUT)/libsgfx-d2d.a: $(call obj,$(D2D_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/examples/d2ddemo$(EXE): examples/d2ddemo.c $(OUT)/libsgfx-d2d.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(D2D_LINK) $(LDFLAGS) $(BACKEND_LIBS) $(D2D_LIBS) $(LDLIBS) -o $@

# Direct3D uses the headers of softgl.
$(call obj,$(D3D_SRCS)): SGFX_CFLAGS += -I$(SOFTGL)/include

$(OUT)/libsgfx-d3d.a: $(call obj,$(D3D_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-d3d8.a: $(call obj,$(D3D8_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/libsgfx-d3d9.a: $(call obj,$(D3D9_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/examples/d3d9cube$(EXE): examples/d3d9cube.c $(OUT)/libsgfx-d3d9.a $(OUT)/libsgfx-d3d.a $(OUT)/libsgfx-ddraw.a \
  $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(D3D9_LINK) $(LDFLAGS) $(BACKEND_LIBS) $(D3D_LIBS) $(LDLIBS) -o $@

$(OUT)/examples/d3d8cube$(EXE): examples/d3d8cube.c $(OUT)/libsgfx-d3d8.a $(OUT)/libsgfx-d3d.a $(OUT)/libsgfx-ddraw.a \
  $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(D3D8_LINK) $(LDFLAGS) $(BACKEND_LIBS) $(D3D_LIBS) $(LDLIBS) -o $@

$(OUT)/libsgfx-d3drm.a: $(call obj,$(D3DRM_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/examples/rmscene$(EXE): examples/rmscene.c $(OUT)/libsgfx-d3drm.a $(OUT)/libsgfx-d3d.a $(OUT)/libsgfx-ddraw.a \
  $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(D3DRM_LINK) $(LDFLAGS) $(BACKEND_LIBS) $(D3D_LIBS) $(LDLIBS) -o $@

# Glide uses the headers of softgl.
$(call obj,$(GLIDE_SRCS)): SGFX_CFLAGS += -I$(SOFTGL)/include

$(OUT)/libsgfx-glide.a: $(call obj,$(GLIDE_SRCS))
	rm -f $@
	$(AR) rcs $@ $^

$(OUT)/examples/grdemo$(EXE): examples/grdemo.c $(OUT)/libsgfx-glide.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(GLIDE_LINK) $(LDFLAGS) $(BACKEND_LIBS) $(D3D_LIBS) $(LDLIBS) -o $@

D3D_EXAMPLES := $(OUT)/examples/d3dcube$(EXE) $(OUT)/examples/d3dexec$(EXE) $(OUT)/examples/d3dstage$(EXE) $(OUT)/examples/d3dtnl$(EXE)
$(D3D_EXAMPLES): $(OUT)/examples/%$(EXE): examples/%.c $(OUT)/libsgfx-d3d.a $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(D3D_LINK) $(LDFLAGS) $(BACKEND_LIBS) $(D3D_LIBS) $(LDLIBS) -o $@

$(OUT)/examples/ddplasma$(EXE): examples/ddplasma.c $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a $(LDFLAGS) $(BACKEND_LIBS) $(LDLIBS) -o $@

$(OUT)/examples/diinput$(EXE): examples/diinput.c $(OUT)/libsgfx-dinput.a $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(OUT)/libsgfx-dinput.a $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a $(LDFLAGS) \
	  $(BACKEND_LIBS) $(LDLIBS) -o $@

$(OUT)/examples/dsplay$(EXE): examples/dsplay.c $(OUT)/libsgfx-dsound.a $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(OUT)/libsgfx-dsound.a $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a $(LDFLAGS) \
	  $(BACKEND_LIBS) $(LDLIBS) -o $@

# wingdemo links the WinG objects, not libsgfx-wing.a. On Win16 the
# import list of the toolchain has the functions of WING.DLL, and the
# linker uses an import before it searches a library. See docs/wing.md.
$(OUT)/examples/wingdemo$(EXE): examples/wingdemo.c $(call obj,$(WING_SRCS)) $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(call obj,$(WING_SRCS)) $(OUT)/libsgfx.a $(LDFLAGS) $(BACKEND_LIBS) $(LDLIBS) -o $@

# The tests use the memory back end, in a build of their own.
TESTS := core_test ddraw_test wing_test
ifeq ($(DINPUT),1)
TESTS += dinput_test dinput8_test
endif
ifeq ($(DSOUND),1)
TESTS += dsound_test
endif
ifeq ($(DMUSIC),1)
TESTS += dmusic_test
endif
ifeq ($(D3D),1)
TESTS += d3d_test d3drm_test d3d8_test d3d9_test
endif
ifeq ($(GLIDE),1)
TESTS += glide_test
endif
ifeq ($(DPLAY),1)
TESTS += dplay_test dplay8_test
endif
ifeq ($(DPLAY)$(DSOUND),11)
TESTS += dvoice_test
endif
ifeq ($(D2D),1)
TESTS += d2d_test dwrite_test wic_test
endif

check:
	$(MAKE) BACKEND=memory OUT=$(OUT)/test CC="$(CC)" AR="$(AR)" CFLAGS="$(CFLAGS)" EXE= D3D=$(D3D) GLIDE=$(GLIDE) \
	  DINPUT=$(DINPUT) DSOUND=$(DSOUND) DMUSIC=$(DMUSIC) DPLAY=$(DPLAY) D2D=$(D2D) tests
	@set -e; for t in $(TESTS); do $(OUT)/test/tests/$$t; done

tests: $(addprefix $(OUT)/tests/,$(addsuffix $(EXE),$(TESTS)))

$(OUT)/tests/d3d_test$(EXE): tests/d3d_test.c tests/harness.h $(OUT)/libsgfx-d3d.a $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(D3D_LINK) $(LDFLAGS) $(D3D_LIBS) -o $@

$(OUT)/tests/d3d8_test$(EXE): tests/d3d8_test.c tests/harness.h $(OUT)/libsgfx-d3d8.a $(OUT)/libsgfx-d3d.a \
  $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(D3D8_LINK) $(LDFLAGS) $(D3D_LIBS) -o $@

$(OUT)/tests/d3d9_test$(EXE): tests/d3d9_test.c tests/harness.h $(OUT)/libsgfx-d3d9.a $(OUT)/libsgfx-d3d.a \
  $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(D3D9_LINK) $(LDFLAGS) $(D3D_LIBS) -o $@

$(OUT)/tests/d3drm_test$(EXE): tests/d3drm_test.c tests/harness.h $(OUT)/libsgfx-d3drm.a $(OUT)/libsgfx-d3d.a \
  $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(D3DRM_LINK) $(LDFLAGS) $(D3D_LIBS) -o $@

$(OUT)/tests/glide_test$(EXE): tests/glide_test.c tests/harness.h $(OUT)/libsgfx-glide.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(GLIDE_LINK) $(LDFLAGS) $(D3D_LIBS) -o $@

$(OUT)/tests/dplay_test$(EXE): tests/dplay_test.c tests/harness.h $(OUT)/libsgfx-dplay.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-dplay.a $(OUT)/libsgfx.a $(LDFLAGS) $(DPLAY_LIBS) -o $@

$(OUT)/tests/dplay8_test$(EXE): tests/dplay8_test.c tests/harness.h $(OUT)/libsgfx-dplay.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-dplay.a $(OUT)/libsgfx.a $(LDFLAGS) $(DPLAY_LIBS) -o $@

$(OUT)/tests/dvoice_test$(EXE): tests/dvoice_test.c tests/harness.h $(DVOICE_LINK)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(DVOICE_LINK) $(LDFLAGS) $(DPLAY_LIBS) -o $@

# The Direct2D test also uses the GDI subset (GetDC) of libsgfx-wing.a
# for the DC render target.
$(OUT)/tests/d2d_test$(EXE): tests/d2d_test.c tests/harness.h $(OUT)/libsgfx-d2d.a $(OUT)/libsgfx-wing.a \
  $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-d2d.a $(OUT)/libsgfx-wing.a $(OUT)/libsgfx.a $(LDFLAGS) \
	  $(D2D_LIBS) -o $@

$(OUT)/tests/dwrite_test$(EXE): tests/dwrite_test.c tests/harness.h $(OUT)/libsgfx-d2d.a $(OUT)/libsgfx-wing.a \
  $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-d2d.a $(OUT)/libsgfx-wing.a $(OUT)/libsgfx.a $(LDFLAGS) \
	  $(D2D_LIBS) -o $@

$(OUT)/tests/wic_test$(EXE): tests/wic_test.c tests/harness.h $(OUT)/libsgfx-d2d.a $(OUT)/libsgfx-wing.a \
  $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-d2d.a $(OUT)/libsgfx-wing.a $(OUT)/libsgfx.a $(LDFLAGS) \
	  $(D2D_LIBS) -o $@

$(OUT)/tests/dinput_test$(EXE): tests/dinput_test.c tests/harness.h $(OUT)/libsgfx-dinput.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-dinput.a $(OUT)/libsgfx.a $(LDFLAGS) -o $@

$(OUT)/tests/dinput8_test$(EXE): tests/dinput8_test.c tests/harness.h $(OUT)/libsgfx-dinput.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-dinput.a $(OUT)/libsgfx.a $(LDFLAGS) -o $@

$(OUT)/tests/dsound_test$(EXE): tests/dsound_test.c tests/harness.h $(OUT)/libsgfx-dsound.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-dsound.a $(OUT)/libsgfx.a $(LDFLAGS) -o $@

$(OUT)/tests/dmusic_test$(EXE): tests/dmusic_test.c tests/harness.h $(OUT)/libsgfx-dmusic.a $(OUT)/libsgfx-dsound.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-dmusic.a $(OUT)/libsgfx-dsound.a $(OUT)/libsgfx.a $(LDFLAGS) $(BACKEND_LIBS) $(LDLIBS) -o $@

$(OUT)/tests/%$(EXE): tests/%.c tests/harness.h $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx-wing.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx-wing.a $(OUT)/libsgfx.a $(LDFLAGS) -o $@

clean:
	rm -rf $(OUT)

.PHONY: all examples check tests clean
