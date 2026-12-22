"""comgen.py - shared functions of the header generators of softgfx.

A generator gives each interface as a list of methods in C form, for
example "HRESULT Present(CONST RECT *src, CONST RECT *dst)". This
module writes the DECLARE_INTERFACE_ block of each interface and the C
macros that call its methods (IDirect3DDevice8_Present).

Part of clang-retro softgfx.
SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""

import re

# The methods of IUnknown.
UNKNOWN = [
    "HRESULT QueryInterface(REFIID riid, void **ppvObj)",
    "ULONG AddRef()",
    "ULONG Release()",
]

# Matches the return type, the name and the arguments of a method.
_METHOD = re.compile(r"^\s*(.+?)\s+(\w+)\s*\((.*)\)\s*$")


def parse(method):
    """Splits a method into its return type, its name and its argument
    list (a string, empty for no arguments)."""
    m = _METHOD.match(method)
    if not m:
        raise ValueError("bad method: " + method)
    return m.group(1), m.group(2), m.group(3).strip()


def split_args(args):
    """Splits an argument list at its commas. Gives an empty list for no
    arguments."""
    return [a.strip() for a in args.split(",")] if args else []


def struct_refs(text, pattern):
    """Writes each interface type that matches pattern (a regular
    expression with one group) as "struct Name", so that an interface
    can refer to an interface that is declared after it."""
    return re.sub(r"\b(%s)\b(?=\s*\*)" % pattern, r"struct \1", text)


def declare(name, parent, methods, pattern):
    """Gives the lines of the DECLARE_INTERFACE_ block of the interface
    name, which derives from parent and has the methods (all of them,
    from IUnknown on). pattern matches the interface types that must be
    written as structures."""
    out = ["#undef INTERFACE", "#define INTERFACE %s" % name, "DECLARE_INTERFACE_(%s, %s) {" % (name, parent)]
    for meth in methods:
        ret, mname, args = parse(meth)
        args = struct_refs(args, pattern)
        this = "THIS_ " + args if args else "THIS"
        if ret == "HRESULT":
            out.append("  STDMETHOD(%s)(%s) PURE;" % (mname, this))
        else:
            out.append("  STDMETHOD_(%s, %s)(%s) PURE;" % (struct_refs(ret, pattern), mname, this))
    out += ["};", "#undef INTERFACE", ""]
    return out


def macros(name, methods):
    """Gives the C macros that call the methods of the interface name.
    The macros are for C only: C++ calls the methods directly."""
    out = []
    for meth in methods:
        _, mname, args = parse(meth)
        params = ["p"] + [chr(ord("a") + i) for i in range(len(split_args(args)))]
        out.append("#define %s_%s(%s) (p)->lpVtbl->%s(%s)" % (
            name, mname, ", ".join(params), mname, ", ".join(params)))
    out.append("")
    return out


def guid(name, text):
    """Gives the DEFINE_GUID line of a GUID in registry form
    (XXXXXXXX-XXXX-XXXX-XXXX-XXXXXXXXXXXX)."""
    p = text.split("-")
    b = p[3] + p[4]
    parts = ["0x" + p[0].upper(), "0x" + p[1].upper(), "0x" + p[2].upper()]
    parts += ["0x" + b[i:i + 2].upper() for i in range(0, 16, 2)]
    return "DEFINE_GUID(%s, %s);" % (name, ", ".join(parts))


def pointer_types(names):
    """Gives the pointer typedefs (LPDIRECT3DDEVICE8 and
    PDIRECT3DDEVICE8) of the interfaces."""
    out = []
    for n in names:
        up = n[1:].upper()
        out.append("typedef struct %s *LP%s, *P%s;" % (n, up, up))
    out.append("")
    return out
