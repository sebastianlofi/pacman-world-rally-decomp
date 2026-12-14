#!/usr/bin/env python3
"""RTIME SDK entry points the decompiled game calls, and whether net/RtimeStub.cpp defines them.

Usage:
  python3 -I enhancements/net/rtime_entry_points.py list  <decomp-root>   every declaration in the SDK ranges
  python3 -I enhancements/net/rtime_entry_points.py check <decomp-root>   exit 1 if the stub misses a name

The SDK code lies at 0x004D16C0-0x004ED6B0 and 0x004F3800-0x004F46D0 in PMR.exe. The decomp declares
the functions it calls there with their address in a trailing comment (`extern "C" int SdkSend(...);
// 0x004E2B20`). Names are still stand-ins in places (one address can have several names in different
units), so every declared name needs a definition in the stub. A tree without the address comments
(the publish repository's comment-stripped src/) is checked by name instead: every `extern "C"`
declaration of an `Sdk...` function and every stub name the tree declares.
"""
import os
import re
import sys

RANGES = [(0x004D16C0, 0x004ED6B0), (0x004F3800, 0x004F46D0)]
ADDR = re.compile(r"0x(00[0-9A-Fa-f]{6})")
DECL = re.compile(r"^\s*(?:extern\s+\"C\"\s+)?[\w:<>\*\s&]+?\b(\w+)\s*\(")
STUB = os.path.join(os.path.dirname(os.path.abspath(__file__)), "RtimeStub.cpp")


def in_sdk(a):
    return any(lo <= a < hi for lo, hi in RANGES)


def declarations(root, stub=()):
    out = {}
    for base, _, files in os.walk(os.path.join(root, "src")):
        for f in sorted(files):
            if not f.endswith((".cpp", ".h", ".hh")):
                continue
            path = os.path.join(base, f)
            for n, line in enumerate(open(path, encoding="latin-1"), 1):
                code, _, comment = line.partition("//")
                if "FUNCTION" in comment or not code.strip() or "(" not in code:
                    continue
                if not comment.strip():
                    d = DECL.match(code)
                    if d and code.rstrip().endswith(";") and (
                            (code.lstrip().startswith('extern "C"') and d.group(1).startswith("Sdk"))
                            or d.group(1) in stub):
                        out.setdefault(d.group(1), []).append((0, os.path.relpath(path, root), n))
                    continue
                m = ADDR.match(comment.strip())
                if not m or not in_sdk(int(m.group(1), 16)):
                    continue
                d = DECL.match(code)
                if d:
                    out.setdefault(d.group(1), []).append((int(m.group(1), 16), os.path.relpath(path, root), n))
    return out


def stub_names():
    names = set()
    for line in open(STUB, encoding="utf-8"):
        code = line.partition("//")[0]
        m = re.match(r"^\s*[\w\*\s:]+?\b(\w+)\s*\(", code)
        if m and not code.strip().startswith(("if", "return", "for", "while")):
            names.add(m.group(1))
    return names


def main(argv):
    if len(argv) != 2 or argv[0] not in ("list", "check"):
        print(__doc__)
        return 2
    have = stub_names()
    decls = declarations(argv[1], have)
    if argv[0] == "list":
        for name, where in sorted(decls.items(), key=lambda kv: kv[1][0][0]):
            print(f"0x{where[0][0]:08X}  {name:28s} {', '.join(f'{p}:{n}' for _, p, n in where)}")
        print(f"{len(decls)} names")
        return 0
    missing = sorted(n for n in decls if n not in have)
    for n in missing:
        a, p, line = decls[n][0]
        print(f"missing in RtimeStub.cpp: {n} (0x{a:08X}, {p}:{line})")
    if missing:
        return 1
    print(f"ok: RtimeStub.cpp defines all {len(decls)} SDK entry points declared in {argv[1]}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
