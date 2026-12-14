#!/usr/bin/env python3
"""Link the clang-cl objects of the decomp (Windows x86, MSVC ABI) into a runnable PMR.exe.

The decomp's own from-source link (`scripts/data_audit.py source`) links cl 13.10's objects and learns, from the
matching functions, which names stand for which original address. This helper links the objects clang-cl makes
from the same source with that knowledge; it does not compute anything data_audit.py already does.

LINKDATA is either
  - the published link data of this repository's src/ (port/win32/link: aliases.tsv, defined.tsv, units.tsv and
    SOURCE, written by the decomp's `scripts/publish/export.sh linkdata`; names, original addresses and unit names
    only, no game bytes), so a build from this repository alone needs neither the decomp checkout nor the game's
    exe, or
  - the output directory of the decomp's `python3 -I scripts/data_audit.py source --out DIR` run in the tree the
    objects were compiled from, after a matching build of it (aliases.tsv, units.tsv, placed.json, link/fmod.lib).

MSVC 7.1 (link.exe, lib.exe, libcmt.lib, oldnames.lib, the Vc7 headers) and the Windows import libraries are yours:
--msvc DIR (or MSVC71=DIR) is the folder with Vc7/, --libs DIR the folder with the import libraries (ws2_32,
dinput8, dxguid, kernel32, advapi32, gdi32, glu32, opengl32, shell32, user32, winmm, ole32, uuid; the ones present
are used). The tools run through port/win32/msvc71.sh (wine on Linux / macOS: WINE=, WINEPREFIX=; CrossOver:
CROSSOVER_BOTTLE=; directly on Windows). Without --msvc / MSVC71, a decomp checkout given as TREE is used the old way:
its tools/msvc71, build/data/lib and scripts/msvc71.sh (CrossOver bottle PMWR_BOTTLE).

Usage:
  winlink.py aliases LINKDATA OUT.rsp [--objs OBJDIR]
        the /ALTERNATENAME list: LINKDATA's aliases.tsv (every name the matching build knows by original
        address and defines under another name), plus port/win32/aliases_extra.tsv (names only the native
        build's `#else` branches use, by original address), as `/ALTERNATENAME:<used>=<defined>` lines. With --objs only the
        names those objects leave undefined (the list is valid without it: link.exe ignores an alternate name
        whose symbol is defined).
  winlink.py extra OBJDIR [--msvc DIR | --decomp DIR]
        compiles our replacements for the third-party code of the original link with clang-cl (i686, MSVC 7.1
        headers): net/RtimeStub.cpp (Sony's RTIME SDK) and port/win32/GlExtLoader.cpp (the ATI GL extension
        loader); port/win32/EhCompat.cpp lets MSVC 7.1's C++ frame handler run clang-cl's version-3 EH
        records (`__CxxFrameHandler3`); port/win32/compat stands in for the two C++11 headers RtimeStub needs.
  winlink.py link TREE LINKDATA OBJDIR OUTDIR [--msvc DIR] [--libs DIR] [--extra OBJ ...]
        links OBJDIR/<unit>.obj (the units the matching link takes: LINKDATA/units.tsv) + the extra objects +
        MSVC 7.1 libcmt / oldnames + the Windows import libraries (+ LINKDATA/link/fmod.lib when there is one; the
        enhanced build takes FMOD's names from pmr_enh.lib) with MSVC 7.1 link.exe. TREE is the source tree the
        objects were compiled from (the devirtualised-call wrappers below include its units).
        Objects are copied with their .CRT$ sections read-write (crt_writable). Pass 1 lists what stays
        unresolved: a virtual member that clang-cl called directly (devirtualised) gets the virtual call back
        (vcall_offsets), every other name becomes a trap (write_traps: a function `mov eax, index;
        int3`, a variable 256 zero bytes); both listed in OUTDIR/traps.tsv. Pass 2 writes OUTDIR/PMR.exe and
        PMR.map. Duplicate definitions are linked with /FORCE:MULTIPLE and listed in OUTDIR/duplicates.tsv.
  winlink.py stamp ROOT
        the hash of ROOT's src/ and include/ that LINKDATA/SOURCE records (tree_sha256)
  winlink.py check-stamp ROOT LINKDATA
        exit 0 when LINKDATA was made for exactly ROOT's src/ and include/ (or LINKDATA has no SOURCE file)

clang-cl flags of the objects: --target=i686-pc-windows-msvc -fms-compatibility-version=13.10
/c /O2 /EHsc /std:c++17 /Zc:sizedDealloc- /Zc:alignedNew- /Zc:wchar_t- -imsvc <MSVC 7.1>/Vc7/include /I include /I src,
plus /Ob0 and /arch:IA32 (the real Vector / Quaternion are 16-byte aligned and clang's SSE code
(movaps) trusts that, but local views place them 4- / 8-aligned; cl 13.10 never emits aligned SSE loads, so x87
only, as cl). /Ob0: without inlining clang-cl emits the compiler-generated members (implicit operator=, destructors) that the
matching build places by `sym=` annotations and that the alias list points at; with inlining they exist nowhere.
The link data must belong to the source the objects come from: a stale aliases.tsv after a rename leaves traps,
which is why SOURCE records the tree's hash. Tools: llvm-undname is used when it is on the PATH
(or next to clang-cl), otherwise MSVC 7.1's undname.exe; symbol tables are read here (no llvm-nm needed).
"""
import collections
import importlib.util
import os
import re
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ENH = os.path.dirname(HERE)
CLANG_CL = os.environ.get("CLANG_CL") or shutil.which("clang-cl") or "/opt/homebrew/opt/llvm/bin/clang-cl"
sys.path.insert(0, os.path.join(HERE, "win32"))
from coff import Obj, ObjWriter, CODE  # noqa: E402  (port/win32/coff.py)
RUNNER = os.path.join(HERE, "win32", "msvc71.sh")


class Tools:
    """Where MSVC 7.1 and the import libraries are, and how its programs run (see the module docstring)."""

    def __init__(self, tree=None, msvc=None, libs=None):
        msvc = msvc or os.environ.get("MSVC71")
        self.legacy = None
        if not msvc and tree and os.path.exists(os.path.join(tree, "scripts", "msvc71.sh")):
            self.legacy = tree            # a decomp checkout: its CrossOver wrapper, tools/ and build/data/lib
            msvc = os.path.join(tree, "tools", "msvc71")
            libs = libs or os.path.join(tree, "build", "data", "lib")
        self.msvc = os.path.abspath(msvc) if msvc else None
        self.libs = os.path.abspath(libs) if libs else None

    def include(self):
        if not self.msvc:
            raise SystemExit("winlink: no MSVC 7.1 (--msvc DIR or MSVC71=DIR, the folder with Vc7/)")
        return os.path.join(self.msvc, "Vc7", "include")

    def run(self, tool, args, cwd):
        if self.legacy:
            cmd = [os.path.join(self.legacy, "scripts", "msvc71.sh"), tool, *args]
            env = dict(os.environ, PMWR_BOTTLE=os.environ.get("PMWR_BOTTLE", "pmwr-msvc71-p8"))
        else:
            self.include()
            cmd = ["bash", RUNNER, tool, *args]
            env = dict(os.environ, MSVC71=self.msvc)
        r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, errors="replace", env=env)
        return r.stdout + r.stderr


def read_tsv(path):
    with open(path) as f:
        head = f.readline().rstrip("\n").split("\t")
        return [dict(zip(head, l.rstrip("\n").split("\t"))) for l in f if l.strip()]


def win(p):
    return p.replace("/", "\\")


def atomic_obj(w, path):
    w.write(path + ".tmp")
    os.replace(path + ".tmp", path)


def wait_for_output(paths, txt, timeout=120):
    """link.exe runs under wine (CrossOver can return before the files are written): wait until each exists and its
    size is stable, unless the link reported a fatal error (no output expected)."""
    if re.search(r"fatal error LNK|error LNK1\d\d\d", txt):
        return all(os.path.exists(p) for p in paths)
    import time
    t0, last = time.time(), None
    while time.time() - t0 < timeout:
        cur = [os.path.getsize(p) if os.path.exists(p) else -1 for p in paths]
        if -1 not in cur and cur == last:
            return True
        last = cur
        time.sleep(1)
    return all(os.path.exists(p) for p in paths)


def unresolved_from(text):
    """{symbol: set(objects)} from link.exe's LNK2001 / LNK2019 lines."""
    out = collections.defaultdict(set)
    for line in text.splitlines():
        m = re.search(r"^(.*?) : error LNK20(?:01|19): unresolved external symbol (.*?)(?: referenced in function (.*))?$", line.strip())
        if not m:
            continue
        sym = m.group(2).strip()
        d = re.search(r"\((\S+)\)$", sym)
        if d:
            sym = d.group(1)
        out[sym].add(m.group(1).strip())
    return out


def duplicates_from(text):
    out = collections.defaultdict(set)
    for line in text.splitlines():
        m = re.search(r"^(.*?) : (?:error|warning) LNK(?:2005|4006): (.*?) already defined in (\S+?);?(?: second definition ignored)?$", line.strip())
        if m:
            sym = m.group(2).strip()
            d = re.search(r"\((\S+)\)$", sym)
            out[d.group(1) if d else sym].update({m.group(1).strip(), m.group(3).strip()})
    return out


def is_data_name(sym):
    """A decorated C++ variable / static member (`?x@@3..`, `?x@C@@2..`, `..@@0/1..`) or a C `_g_` global."""
    if sym.startswith("?"):
        return re.match(r"^\?[^@?]+(?:@[^@]+)*@@[0-3]", sym) is not None
    return sym.startswith("_g_")


def symbol_table(path):
    """[(name, section number)] of a COFF object, regular or /bigobj (clang-cl switches to it by itself)."""
    d = open(path, "rb").read()
    if struct.unpack_from("<HH", d, 0) == (0, 0xFFFF):
        nsec, symptr, nsym = struct.unpack_from("<III", d, 44)
        esz, secfmt = 20, "<i"
    else:
        _, nsec, _, symptr, nsym = struct.unpack_from("<HHIII", d, 0)
        esz, secfmt = 18, "<h"
    strtab = symptr + esz * nsym
    out, i = [], 0
    while i < nsym:
        o = symptr + esz * i
        raw = d[o:o + 8]
        if raw[:4] == b"\0\0\0\0":
            off = strtab + struct.unpack_from("<I", raw, 4)[0]
            name = d[off:d.index(b"\0", off)].decode("latin1")
        else:
            name = raw.rstrip(b"\0").decode("latin1")
        sec = struct.unpack_from(secfmt, d, o + 12)[0]
        cls, naux = d[o + esz - 2], d[o + esz - 1]
        if cls == 2:            # external: defined (sec > 0) or undefined (sec 0)
            out.append((name, sec))
        i += 1 + naux
    return out


def undefined_in(objdir):
    """Names the objects reference and none of them defines (their COFF symbol tables)."""
    defined, used = set(), set()
    for dp, _, fs in os.walk(objdir):
        for f in fs:
            if f.endswith(".obj"):
                for name, sec in symbol_table(os.path.join(dp, f)):
                    (defined if sec != 0 else used).add(name)
    return used - defined


def demangle(names, tools):
    """The undecorated form of each decorated name: llvm-undname, or MSVC 7.1's undname.exe."""
    undname = shutil.which("llvm-undname") or os.path.join(os.path.dirname(CLANG_CL), "llvm-undname")
    if os.path.exists(undname):
        out = subprocess.run([undname, *names], capture_output=True, text=True).stdout.split("\n\n")
        return [p.strip().splitlines()[-1] for p in out if p.strip()]
    res = []
    for n in names:
        txt = tools.run("undname", [n], cwd=os.getcwd())
        m = re.search(r'is :- "(.*)"', txt)
        res.append(m.group(1) if m else n)
    return res


EXTRA_ALIASES = os.path.join(HERE, "win32", "aliases_extra.tsv")


def extra_alias_rows(srclink):
    """win32/aliases_extra.tsv (symbol, original_address, why): names only the native builds use (an `#else`
    branch of a cl-only spelling), which the matching build therefore cannot teach; each is resolved to the
    symbol the source link places at that address (placed.json), or to the defined name aliases.tsv gives
    for it. Every row is a stopgap until the source has one declaration."""
    if not os.path.exists(EXTRA_ALIASES):
        return []
    at = {}
    dt = os.path.join(srclink, "defined.tsv")      # published link data: the map below, already made
    if os.path.exists(dt):
        for r in read_tsv(dt):
            at.setdefault(int(r["original_address"], 16), r["defined_as"])
    pj = os.path.join(srclink, "placed.json")
    if os.path.exists(pj):
        import json
        for p in json.load(open(pj)):
            at.setdefault(p["addr"], p["name"])
    for r in read_tsv(os.path.join(srclink, "aliases.tsv")):
        at.setdefault(int(r["original_address"], 16), r["defined_as"])
    out = []
    for r in read_tsv(EXTRA_ALIASES):
        if r.get("symbol", "").startswith("#") or not r.get("symbol"):
            continue
        d = at.get(int(r["original_address"], 16))
        if d and d != r["symbol"]:
            out.append({"symbol": r["symbol"], "original_address": r["original_address"], "defined_as": d})
        else:
            print(f"aliases_extra: {r['symbol']} at {r['original_address']}: no definition placed there")
    return out


def cmd_aliases(srclink, out, objdir=None):
    rows = read_tsv(os.path.join(srclink, "aliases.tsv"))
    known = {r["symbol"] for r in rows}
    rows += [r for r in extra_alias_rows(srclink) if r["symbol"] not in known]
    want = undefined_in(objdir) if objdir else None
    n = 0
    with open(out, "w") as f:
        for r in rows:
            if want is None or r["symbol"] in want:
                f.write(f"/ALTERNATENAME:{r['symbol']}={r['defined_as']}\n")
                n += 1
    print(f"{n} aliases -> {out}" + (f" ({len(rows)} known pairs, {len(want)} names undefined in {objdir})" if want is not None else ""))
    return n


def cmd_extra(objdir, tools):
    os.makedirs(objdir, exist_ok=True)
    srcs = [("net/RtimeStub.cpp", "RtimeStub.obj"), ("port/win32/GlExtLoader.cpp", "GlExtLoader.obj"),
            ("port/win32/EhCompat.cpp", "EhCompat.obj")]
    ok = True
    for src, obj in srcs:
        cmd = [CLANG_CL, "--target=i686-pc-windows-msvc", "-fms-compatibility-version=13.10", "/c", "/O2", "/EHsc",
               "/std:c++17", "/Zc:wchar_t-", "/DPMR_ENHANCED=1", "-imsvc", os.path.join(HERE, "win32", "compat"),
               "-imsvc", tools.include(), "/I", ENH, "/Tp", os.path.join(ENH, src), "/Fo" + os.path.join(objdir, obj)]
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode:
            ok = False
            print(f"FAIL {src}\n{r.stdout}{r.stderr}")
        else:
            print(f"ok   {src} -> {obj}")
    return ok


def crt_writable(src, dst):
    """Copy of a COFF object whose .CRT$* sections (the dynamic-initialiser and terminator tables) are read-write.
    clang-cl marks them read-only, as the current MSVC runtime does; MSVC 7.1's libcmt has its __xc_a / __xc_z
    brackets in read-write .CRT$XCA / $XCZ, and link.exe groups sections of one name by their attributes, so with
    other attributes the game's initialiser table lands in a separate .CRT section outside the brackets and no
    global constructor runs. Returns whether anything was changed."""
    d = bytearray(open(src, "rb").read())
    nsec, opt = struct.unpack_from("<H", d, 2)[0], struct.unpack_from("<H", d, 16)[0]
    changed = False
    for i in range(nsec):
        o = 20 + opt + 40 * i
        if bytes(d[o:o + 5]) == b".CRT$":
            ch = struct.unpack_from("<I", d, o + 36)[0]
            if not ch & 0x80000000:
                struct.pack_into("<I", d, o + 36, ch | 0x80000000)
                changed = True
    if changed:
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        open(dst, "wb").write(d)
    return changed


UNIT_FLAGS = ["--target=i686-pc-windows-msvc", "-fms-compatibility-version=13.10", "/c", "/O2", "/EHsc", "/std:c++17",
              "/Zc:sizedDealloc-", "/Zc:alignedNew-", "/Zc:wchar_t-", "/w"]


def ms_number(s, i):
    """A number in Microsoft mangling at s[i:]: '0'-'9' = 1-10, else hex digits A-P ended by '@'. -> (value, end)."""
    if s[i].isdigit():
        return int(s[i]) + 1, i + 1
    v = 0
    while s[i] != "@":
        v = v * 16 + ord(s[i]) - ord("A")
        i += 1
    return v, i + 1


def vcall_offsets(tree, outdir, wanted, tools):
    """{name: vtable byte offset} for virtual member functions that clang-cl calls directly where cl made a virtual
    call. clang devirtualises a call on an object whose type it knows (a member object of a local view:
    `mgr->m_e34.Get(...)`); cl 13.10 does not, and the decomp's local view never defines the slot (the object's
    real class does, under another name). The slot comes from clang itself: a wrapper unit includes the referencing
    unit and takes the member's address, which makes clang emit the MSVC vcall thunk ??_9<class>@@$B<offset>AE.
    wanted: {name: unit source path}."""
    names = sorted(wanted)
    if not names:
        return {}
    pretty = demangle(names, tools)
    sig = re.compile(r"^(?:public|protected|private): virtual (.*?) __thiscall ((?:[\w:<>, ]+::)?)(\w+)\((.*)\)( const)?$")
    by_unit = collections.defaultdict(list)
    for n, pr in zip(names, pretty):
        m = sig.match(pr)
        if m:
            by_unit[wanted[n]].append((n, m))
    vdir = os.path.join(outdir, "vcall")
    os.makedirs(vdir, exist_ok=True)
    out = {}
    for k, (unit, items) in enumerate(sorted(by_unit.items())):
        src = [f'#include "{os.path.join(tree, unit)}"']
        for j, (n, m) in enumerate(items):
            ret, cls, fn, params, const = m.groups()
            params = "" if params == "void" else params
            src.append(f"{ret} (__thiscall {cls[:-2]}::* pmr_vcall_{j})({params}){const or ''} = &{cls}{fn};")
        cpp, obj = os.path.join(vdir, f"u{k}.cpp"), os.path.join(vdir, f"u{k}.obj")
        open(cpp, "w").write("\n".join(src) + "\n")
        r = subprocess.run([CLANG_CL, *UNIT_FLAGS, "-Xclang", "-fno-access-control", "-imsvc", tools.include(),
                            "/I", "include", "/I", "src", "/Tp", cpp, "/Fo" + obj], cwd=tree, capture_output=True,
                           text=True)
        if r.returncode:
            print(f"vcall wrapper for {unit} failed:\n{r.stderr[-1500:]}")
            continue
        o = Obj(obj)
        byname = {s.name: s for s in o.symbols.values()}
        for j, (n, m) in enumerate(items):
            v = byname.get(f"?pmr_vcall_{j}@@3P8{m.group(2).rstrip(':').split('::')[-1]}") or next(
                (s for s in o.symbols.values() if s.name.startswith(f"?pmr_vcall_{j}@@") and s.sec > 0), None)
            if not v:
                continue
            sec = o.sections[v.sec - 1]
            for off, si, _ in sec.relocs:
                t = o.symbols[si].name
                if off == v.value and t.startswith("??_9") and "@@$B" in t:
                    out[n] = ms_number(t, t.index("@@$B") + 4)[0]
    return out


def write_traps(names, vcalls, path):
    """traps.obj: each name a distinct trap (code: `mov eax, index; int3`, 8 bytes; data: 256 bytes of .bss), except
    that the names in vcalls get the virtual call clang-cl devirtualised: `mov eax, [ecx]; jmp [eax + offset]` (the
    vcall thunk; `this` stays in ecx)."""
    w = ObjWriter()
    traps = [n for n in names if n not in vcalls]
    code = [n for n in traps if not is_data_name(n)]
    data = [n for n in traps if is_data_name(n)]
    stubs = sorted(vcalls)
    rows = [(i, n, "code") for i, n in enumerate(code)] + [(i, n, "data") for i, n in enumerate(data)]
    body = b"".join(b"\xB8" + struct.pack("<I", i) + b"\xCC\xCC\xCC" for i in range(len(code)))
    for n in stubs:
        body += b"\x8B\x01\xFF\xA0" + struct.pack("<I", vcalls[n])
    if body:
        sec = w.add_section(".text", CODE, body, align=16)
        for i, n in enumerate(code):
            w.add_symbol(n, 8 * i, sec, func=True)
        for i, n in enumerate(stubs):
            w.add_symbol(n, 8 * len(code) + 8 * i, sec, func=True)
            rows.append((i, n, f"vcall +0x{vcalls[n]:X}"))
    if data:
        dsec = w.add_section(".bss", 0xC0000080, uninit_size=256 * len(data), align=16)
        for i, n in enumerate(data):
            w.add_symbol(n, 256 * i, dsec)
    atomic_obj(w, path)
    return rows


def run_link(tools, outdir, args, rsp):
    with open(os.path.join(outdir, rsp), "w") as f:
        f.write("\n".join(args) + "\n")
    return tools.run("link", ["@" + rsp], cwd=outdir)


def code_referenced(unres, objs):
    """The names of unres that some object references from a code section (not only from a vtable)."""
    by_base = {os.path.basename(o): o for o in objs}
    out = set()
    for n, refs in unres.items():
        for r in refs:
            if r not in by_base:
                continue
            o = Obj(by_base[r])
            for sec in o.sections:
                if sec.ch & 0x20 and any(o.symbols[si].name == n for _, si, _ in sec.relocs):
                    out.add(n)
                    break
    return out


def cmd_link(tree, srclink, objdir, outdir, extra, tools):
    os.makedirs(outdir, exist_ok=True)
    q = lambda p: '"' + win(os.path.relpath(os.path.abspath(p), outdir)) + '"'
    units = [r["unit"] for r in read_tsv(os.path.join(srclink, "units.tsv")) if r["linked"] == "1"]
    objs, missing = [], []
    for u in units:
        o = os.path.join(objdir, u + ".obj")
        (objs if os.path.exists(o) else missing).append(o)
    if missing:
        print(f"{len(missing)} units have no clang-cl object: " + ", ".join(os.path.relpath(m, objdir) for m in missing[:10]))
    patched = 0
    for i, o in enumerate(objs):
        p = os.path.join(outdir, "crt_rw", os.path.relpath(o, objdir))
        if crt_writable(o, p):
            objs[i] = p
            patched += 1
    extra = list(extra)
    for i, o in enumerate(extra):
        p = os.path.join(outdir, "crt_rw", "extra", os.path.basename(o))
        if crt_writable(o, p):
            extra[i] = p
            patched += 1
    print(f"{len(objs)} units, {len(extra)} extra objects; {patched} with their .CRT$ sections made read-write")
    libdir = tools.libs
    if not libdir or not os.path.isdir(libdir):
        raise SystemExit(f"winlink: no import library folder ({libdir}; --libs DIR)")
    names = ("ws2_32", "glu32", "dinput8", "dxguid", "kernel32", "advapi32", "gdi32", "opengl32", "shell32", "user32",
             "winmm", "ole32", "uuid")
    have = {f.lower(): f for f in os.listdir(libdir)}
    libs = ["libcmt.lib", "oldnames.lib"] + [q(os.path.join(libdir, have[l + ".lib"])) for l in names if l + ".lib" in have]
    lacking = [l for l in names if l + ".lib" not in have]
    if lacking:
        print("import libraries not in " + libdir + ": " + ", ".join(l + ".lib" for l in lacking))
    if os.path.exists(os.path.join(srclink, "link", "fmod.lib")):     # a decomp source link's (unused by pmr_enh.lib)
        libs.append(q(os.path.join(srclink, "link", "fmod.lib")))
    alias_rsp = os.path.join(outdir, "alias.rsp")
    cmd_aliases(srclink, alias_rsp, objdir)
    base = ["/NOLOGO", "/SUBSYSTEM:WINDOWS,4.0", "/BASE:0x400000", "/OPT:REF", "/OPT:NOICF", "/FORCE:MULTIPLE",
            "/MAP:PMR.map", "/OUT:PMR.exe", "/NODEFAULTLIB:LIBC", "/NODEFAULTLIB:libcp", "/NODEFAULTLIB:uuid.lib",
            "/INCLUDE:_c_dfDIKeyboard", "/INCLUDE:_c_dfDIJoystick", "/INCLUDE:_c_dfDIMouse2"]
    alias = open(alias_rsp).read().split()
    inputs = [q(o) for o in objs] + [q(e) for e in extra]
    for f in ("PMR.exe", "PMR.map"):
        if os.path.exists(os.path.join(outdir, f)):
            os.remove(os.path.join(outdir, f))
    txt1 = run_link(tools, outdir, base + alias + inputs + libs, "link1.rsp")
    open(os.path.join(outdir, "link1.log"), "w").write(txt1)
    unres = unresolved_from(txt1)
    dups = duplicates_from(txt1)
    with open(os.path.join(outdir, "duplicates.tsv"), "w") as f:
        f.write("symbol\tdefined_in\n")
        for s in sorted(dups):
            f.write(f"{s}\t{','.join(sorted(dups[s]))}\n")
    unit_of = {os.path.basename(o): os.path.relpath(o, os.path.join(outdir, "crt_rw")) if o.startswith(os.path.join(outdir, "crt_rw"))
               else os.path.relpath(o, objdir) for o in objs}
    code_refs = code_referenced(unres, objs)
    wanted = {n: unit_of[sorted(unres[n])[0]][:-4] for n in unres if n in code_refs and "@@U" in n and not n.startswith("??1")
              and sorted(unres[n])[0] in unit_of}
    vcalls = vcall_offsets(tree, outdir, wanted, tools)
    traps = write_traps(sorted(unres), vcalls, os.path.join(outdir, "traps.obj"))
    with open(os.path.join(outdir, "traps.tsv"), "w") as f:
        f.write("index\tsymbol\tkind\treferenced_by\n")
        for i, n, k in traps:
            f.write(f"{i}\t{n}\t{k}\t{','.join(sorted(os.path.basename(r) for r in unres[n]))}\n")
    print(f"pass 1: {len(unres)} unresolved -> traps.obj ({sum(1 for t in traps if t[2] == 'code')} code, "
          f"{len(vcalls)} devirtualised calls made virtual again), "
          f"{len(dups)} names defined more than once")
    for f in ("PMR.exe", "PMR.map"):
        if os.path.exists(os.path.join(outdir, f)):
            os.remove(os.path.join(outdir, f))
    txt2 = run_link(tools, outdir, base + alias + inputs + ['"traps.obj"'] + libs, "link2.rsp")
    open(os.path.join(outdir, "link2.log"), "w").write(txt2)
    errs = [l for l in txt2.splitlines() if "error" in l and "LNK2005" not in l]
    ok = wait_for_output([os.path.join(outdir, "PMR.exe"), os.path.join(outdir, "PMR.map")], txt2)
    print("pass 2: " + (f"wrote {os.path.join(outdir, 'PMR.exe')}" if ok else "link failed") +
          (f"; {len(errs)} errors:\n  " + "\n  ".join(errs[:20]) if errs else ""))
    return ok


def tree_hash(root):
    """sha256 over src/ and include/: every file's path (sorted, '/'-separated) and the sha256 of its bytes, with CR LF
    read as LF (a Windows checkout with core.autocrlf gives the same hash)."""
    import hashlib
    h = hashlib.sha256()
    files = []
    for top in ("src", "include"):
        for dp, dns, fs in os.walk(os.path.join(root, top)):
            dns.sort()
            files += [os.path.relpath(os.path.join(dp, f), root).replace(os.sep, "/") for f in fs if f != ".DS_Store"]
    for rel in sorted(files):
        h.update(rel.encode() + b"\0" + hashlib.sha256(open(os.path.join(root, rel), "rb").read().replace(b"\r\n", b"\n")).hexdigest().encode() + b"\n")
    return h.hexdigest()


def read_source(linkdata):
    p = os.path.join(linkdata, "SOURCE")
    if not os.path.exists(p):
        return None
    return dict(l.split(None, 1) for l in open(p).read().splitlines() if l.strip())


def main(argv):
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    cmd, rest = argv[0], argv[1:]
    def opt(name, n=1):
        if name in rest:
            i = rest.index(name)
            vals = rest[i + 1:i + 1 + n] if n else [a for a in rest[i + 1:] if not a.startswith("--")]
            del rest[i:i + 1 + len(vals)]
            return vals
        return None
    if cmd == "aliases":
        o = opt("--objs")
        cmd_aliases(rest[0], rest[1], o[0] if o else None)
        return 0
    msvc, libs, dec = opt("--msvc"), opt("--libs"), opt("--decomp")
    if cmd == "extra":
        tools = Tools(dec[0] if dec else os.environ.get("PMR_DECOMP"), msvc and msvc[0], libs and libs[0])
        return 0 if cmd_extra(rest[0], tools) else 1
    if cmd == "link":
        extra = opt("--extra", 0) or []
        tools = Tools(rest[0], msvc and msvc[0], libs and libs[0])
        return 0 if cmd_link(rest[0], rest[1], rest[2], rest[3], extra, tools) else 1
    if cmd == "stamp":
        print(tree_hash(rest[0]))
        return 0
    if cmd == "check-stamp":
        src = read_source(rest[1])
        if src is None:
            print(f"{rest[1]}: no SOURCE file (not checked)")
            return 0
        have = tree_hash(rest[0])
        if src.get("tree_sha256") == have:
            print(f"link data matches {rest[0]} (decomp {src.get('rev', '?')})")
            return 0
        print(f"link data {rest[1]} was made for another src/ + include/ (decomp {src.get('rev', '?')}, "
              f"{src.get('tree_sha256', '?')[:12]}; this tree {have[:12]})")
        return 1
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
