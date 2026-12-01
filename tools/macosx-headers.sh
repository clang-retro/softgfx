#!/bin/sh
# macosx-headers.sh SDK DIR - makes DIR a sysroot with only the headers
# of a clang-retro/macosx-sdk checkout (SDK): DIR/usr/include and
# DIR/System/Library/Frameworks. It is enough to compile, not to link.
#
# Part of clang-retro softgfx.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -eu
SDK=$(cd "${1:?usage: macosx-headers.sh SDK DIR}" && pwd)
DIR=${2:?usage: macosx-headers.sh SDK DIR}
mkdir -p "$DIR/usr" "$DIR/System/Library"
ln -sfn "$SDK/include" "$DIR/usr/include"
ln -sfn "$SDK/frameworks" "$DIR/System/Library/Frameworks"
