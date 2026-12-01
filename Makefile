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

UNAME := $(shell uname -s 2>/dev/null)
ifeq ($(UNAME),Darwin)
BACKEND ?= carbon
else
BACKEND ?= x11
endif

SGFX_CFLAGS := -std=gnu99 -Wall -Wextra -Iinclude

ifeq ($(BACKEND),x11)
BACKEND_LIBS ?= -lX11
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

CORE_SRCS := src/core/blit.c src/core/palette.c src/core/app.c src/core/alloc.c src/platform/$(BACKEND).c
WING_SRCS := src/wing/wing.c $(GDI_SRC)
DDRAW_SRCS := src/ddraw/ddraw.c src/ddraw/surface.c src/ddraw/palette.c src/ddraw/guids.c

LIBS := $(OUT)/libsgfx.a
ifeq ($(WING),1)
LIBS += $(OUT)/libsgfx-wing.a
endif
ifeq ($(DDRAW),1)
LIBS += $(OUT)/libsgfx-ddraw.a
endif

EXAMPLES :=
ifeq ($(DDRAW),1)
EXAMPLES += $(OUT)/examples/ddplasma$(EXE)
endif
ifeq ($(WING),1)
EXAMPLES += $(OUT)/examples/wingdemo$(EXE)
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

$(OUT)/examples/ddplasma$(EXE): examples/ddplasma.c $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx.a $(LDFLAGS) $(BACKEND_LIBS) $(LDLIBS) -o $@

# wingdemo links the WinG objects, not libsgfx-wing.a. On Win16 the
# import list of the toolchain has the functions of WING.DLL, and the
# linker uses an import before it searches a library. See docs/wing.md.
$(OUT)/examples/wingdemo$(EXE): examples/wingdemo.c $(call obj,$(WING_SRCS)) $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) $< $(call obj,$(WING_SRCS)) $(OUT)/libsgfx.a $(LDFLAGS) $(BACKEND_LIBS) $(LDLIBS) -o $@

# The tests use the memory back end, in a build of their own.
TESTS := core_test ddraw_test wing_test

check:
	$(MAKE) BACKEND=memory OUT=$(OUT)/test CC="$(CC)" AR="$(AR)" CFLAGS="$(CFLAGS)" EXE= tests
	@set -e; for t in $(TESTS); do $(OUT)/test/tests/$$t; done

tests: $(addprefix $(OUT)/tests/,$(addsuffix $(EXE),$(TESTS)))

$(OUT)/tests/%$(EXE): tests/%.c tests/harness.h $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx-wing.a $(OUT)/libsgfx.a
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SGFX_CFLAGS) -Isrc $< $(OUT)/libsgfx-ddraw.a $(OUT)/libsgfx-wing.a $(OUT)/libsgfx.a $(LDFLAGS) -o $@

clean:
	rm -rf $(OUT)

.PHONY: all examples check tests clean
