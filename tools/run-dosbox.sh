#!/bin/sh
# run-dosbox.sh EXE PATTERN [ARGS] - runs a 32-bit DOS program in
# DOSBox-X and checks that its output has a line that starts with
# PATTERN. Gives 0 when it does.
#
#   DOSBOXX   the DOSBox-X program (default: dosbox-x)
#   TIMEOUT   seconds before DOSBox-X is stopped (default: 120)
#   SHOT      when set, a PNG file for a screenshot taken SHOT_DELAY
#             seconds (default 6) after the start (needs xvfb-run and
#             ImageMagick)
#   AUTOTYPE  when set, the arguments of the AUTOTYPE command of
#             DOSBox-X, which types keys while the program runs
#             (for example "-w 2 -p 0.5 a")
#   SB        when set, DOSBox-X has a Sound Blaster 16 (it sets the
#             BLASTER variable); else it has no sound card
#
# Part of clang-retro softgfx.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -u
EXE=${1:?usage: run-dosbox.sh EXE PATTERN [ARGS]}
PATTERN=${2:?usage: run-dosbox.sh EXE PATTERN [ARGS]}
shift 2
DOSBOXX=${DOSBOXX:-dosbox-x}
TIMEOUT=${TIMEOUT:-120}
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
cp "$EXE" "$D/RUN.EXE" || exit 1
if [ -n "${SB:-}" ]; then SBTYPE=sb16; else SBTYPE=none; fi
cat >"$D/run.conf" <<EOF2
[sdl]
output=surface
[dosbox]
machine=svga_s3
memsize=64
[cpu]
cycles=max
core=normal
[mixer]
nosound=true
[speaker]
pcspeaker=false
[sblaster]
sbtype=$SBTYPE
[autoexec]
mount c "$D"
c:
${AUTOTYPE:+AUTOTYPE $AUTOTYPE}
RUN.EXE $* > OUT.TXT
exit
EOF2
if [ -n "${SHOT:-}" ]; then
  xvfb-run -a -s "-screen 0 1024x768x24" sh -c "
    timeout \"$TIMEOUT\" \"$DOSBOXX\" -conf \"$D/run.conf\" -exit >/dev/null 2>&1 &
    sleep \${SHOT_DELAY:-6}
    import -window root \"$SHOT\"
    wait"
else
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
    timeout "$TIMEOUT" "$DOSBOXX" -conf "$D/run.conf" -exit >/dev/null 2>&1
fi
tr -d '\r' <"$D/OUT.TXT" 2>/dev/null
tr -d '\r' <"$D/OUT.TXT" 2>/dev/null | grep -q "^$PATTERN"
