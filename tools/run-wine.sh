#!/bin/sh
# run-wine.sh EXE PATTERN [ARGS] - runs a Windows program (Win16 or
# Win32) in Wine under xvfb-run and checks that its output has a line
# that starts with PATTERN. Gives 0 when it does.
#
#   WINE      the Wine program (default: wine)
#   TIMEOUT   seconds before the program is stopped (default: 120)
#   SHOT      when set, a PNG file for a screenshot taken SHOT_DELAY
#             seconds (default 8) after the start (needs ImageMagick)
#   INPUT     when set, a command that sends input (for example with
#             xdotool) INPUT_DELAY seconds (default 4) after the start
#
# Part of clang-retro softgfx.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -u
EXE=${1:?usage: run-wine.sh EXE PATTERN [ARGS]}
PATTERN=${2:?usage: run-wine.sh EXE PATTERN [ARGS]}
shift 2
WINE=${WINE:-wine}
TIMEOUT=${TIMEOUT:-120}
WINEDEBUG=${WINEDEBUG:--all}
export WINEDEBUG
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT
xvfb-run -a -s "-screen 0 1024x768x24" sh -c "
  timeout \"$TIMEOUT\" \"$WINE\" \"$EXE\" $* >\"$OUT\" 2>&1 &
  if [ -n \"${INPUT:-}\" ]; then (sleep \${INPUT_DELAY:-4}; ${INPUT:-}) & fi
  if [ -n \"${SHOT:-}\" ]; then sleep \${SHOT_DELAY:-8}; import -window root \"${SHOT:-}\"; fi
  wait"
tr -d '\r' <"$OUT"
tr -d '\r' <"$OUT" | grep -q "^$PATTERN"
