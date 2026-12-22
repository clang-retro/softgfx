"""gen-digenre.py - makes include/dinputgenre.h from tools/digenre.txt.

The file has the genres of DirectInput 8 action mapping and the names of
their actions, from the published DirectInput reference. The reference
gives the names and the priorities, but not the values. This script
gives each name a value in the encoding of the DISEM_ macros of dinput.h:
the genre number, the type (axis, button or POV from the prefix of the
name), the priority, and the number of the action in its genre.

Usage: python3 tools/gen-digenre.py

Part of clang-retro softgfx.
SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""

import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# The DISEM_TYPE_ value of each prefix.
TYPES = {"DIAXIS": 0x200, "DIBUTTON": 0x400, "DIHATSWITCH": 0x600}
PRI2 = 0x4000

# The preferred axis (DISEM_HINT_ value) of the last word of an axis
# name. BuildActionMap selects that axis when it is free.
HINT_X, HINT_Y, HINT_Z, HINT_RX, HINT_RY, HINT_RZ, HINT_SLIDER = range(1, 8)
HINTS = {
    "LATERAL": HINT_X, "STEER": HINT_X, "TURN": HINT_X, "BANK": HINT_X, "SIDESTEP": HINT_X,
    "MOVE": HINT_Y, "PITCH": HINT_Y, "ACCELERATE": HINT_Y, "ACCEL_AND_BRAKE": HINT_Y,
    "CLIMB": HINT_Y, "SPEED": HINT_Y, "LOOKUPDOWN": HINT_Y,
    "THROTTLE": HINT_Z, "INOUT": HINT_Z, "COLLECTIVE": HINT_Z,
    "ROTATEX": HINT_RX, "ROTATEY": HINT_RY,
    "ROTATE": HINT_RZ, "ROTATEZ": HINT_RZ, "RUDDER": HINT_RZ, "BRAKE": HINT_RZ, "PEDAL": HINT_RZ,
    "SLIDER": HINT_SLIDER, "SLIDER2": HINT_SLIDER, "FLAPS": HINT_SLIDER,
}


def hint(name):
    """Gives the preferred axis of an axis name, or 0."""
    if not name.startswith("DIAXIS_"):
        return 0
    words = name.split("_", 2)[2]  # the part after the genre code
    return HINTS.get(words, 0)


def parse(path):
    """Reads the data file. Gives a list of (genre, description,
    [(priority, name)])."""
    genres = []
    with open(path) as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            word, rest = line.split(" ", 1)
            if word == "genre":
                name, desc = rest.split(" ", 1)
                genres.append((name, desc, []))
            else:
                genres[-1][2].append((int(word), rest))
    return genres


def value(genre, pri, index, name):
    """Gives the semantic value of action number index of a genre."""
    prefix = name.split("_", 1)[0]
    if prefix not in TYPES:
        raise ValueError("bad action name: " + name)
    if index > 0xFF:
        raise ValueError("too many actions in a genre")
    return ((genre << 24) | (hint(name) << 16) | TYPES[prefix] | (PRI2 if pri == 2 else 0) |
            index)


def main():
    genres = parse(os.path.join(ROOT, "tools", "digenre.txt"))
    out = [
        "/* dinputgenre.h - the genres and the actions of DirectInput 8 action",
        " * mapping, for clang-retro softgfx. dinput.h includes this file.",
        " *",
        " * Made by tools/gen-digenre.py from tools/digenre.txt. Do not edit.",
        " * The names are from the published DirectInput reference. The values",
        " * are of softgfx: refer to the DISEM_ macros of dinput.h.",
        " *",
        " * Part of clang-retro softgfx.",
        " * SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception",
        " */",
        "#ifndef SGFX_DINPUTGENRE_H",
        "#define SGFX_DINPUTGENRE_H",
        "",
    ]
    for g, (name, desc, actions) in enumerate(genres, 1):
        out.append("/* %s: %s */" % (name, desc))
        out.append("#define %s 0x%08X" % (name, g << 24))
        for i, (pri, act) in enumerate(actions, 1):
            out.append("#define %s 0x%08X" % (act, value(g, pri, i, act)))
        out.append("")
    out.append("#endif")
    with open(os.path.join(ROOT, "include", "dinputgenre.h"), "w") as f:
        f.write("\n".join(out) + "\n")


if __name__ == "__main__":
    main()
