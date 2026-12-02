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
#   PKTDRV    when set, a packet driver for an NE2000 card. DOSBox-X
#             then has an NE2000 card at port 0x300, IRQ 3, on a slirp
#             network (the guest is 10.0.2.15, the host is 10.0.2.2),
#             and the packet driver loads at interrupt 0x60 first
#   UDPFWD    with PKTDRV: UDP ports of the host that go to the guest
#             (the udp_port_forwards of DOSBox-X, for example
#             "47711:47711")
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
NETCONF=
NETCMD=
if [ -n "${PKTDRV:-}" ]; then
  cp "$PKTDRV" "$D/PKT.COM" || exit 1
  NETCONF="[ne2000]
ne2000=true
nicbase=300
nicirq=3
backend=slirp
[ethernet, slirp]
udp_port_forwards=${UDPFWD:-}"
  NETCMD="PKT.COM 0x60 3 0x300 > NET.TXT"
fi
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
$NETCONF
[autoexec]
mount c "$D"
c:
$NETCMD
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
if [ -n "${PKTDRV:-}" ]; then tr -d '\r' <"$D/NET.TXT" 2>/dev/null; fi
tr -d '\r' <"$D/OUT.TXT" 2>/dev/null
tr -d '\r' <"$D/OUT.TXT" 2>/dev/null | grep -q "^$PATTERN"
