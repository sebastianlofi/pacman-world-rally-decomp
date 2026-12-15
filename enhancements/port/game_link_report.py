#!/usr/bin/env python3
"""The link report of the native game binary (pmr_game, game.cmake).

    python3 -I game_link_report.py <build dir> [--audit <data_audit out dir>] [--out <dir>] [--label <text>]

Reads the CMake build of pmr_game (Makefile generator), runs pmr_game's own link command on the objects that
compiled, and classifies every undefined and every duplicate symbol. Re-run it each round: the counts per class are
the list of what the native build still misses.

Classes (undefined names)
  alias        the address is defined in the game, under another name: a local view's spelling of a callee or a
               global (the matching link resolves it with /ALTERNATENAME). Fixed by one declaration per function
               (class unification). detail = the name it is defined as.
  platform     Win32 / OpenGL / GLU / WGL / DirectInput / Winsock / winmm: needs a hook or a shim (enhancements/).
  fmod         FSOUND_*: hooks/13-audio.patch routes these to audio/Fsound.
  cl-only      defined only by a cl / clang-cl branch or blob of the Windows link (the ATI GL extension pointers
               g_8693E8..g_869548, pmr_strlcpy): port/game/ gives the native definition.
  pack         the 64-bit pack loader's functions (DataPack_Base, UpdatePointers, quad packs): port/DataPackLoad64.
  rtime        an RTIME SDK entry point: net/RtimeStub.
  signature    the same Scope::Name is defined natively with another parameter list (or as a non-member / member).
  itanium      only the Itanium ABI asks for it: a template instantiation (ProcessLib<GameProcesses>::Start*), a
               local view's virtual slot named by a vtable clang emits, typeinfo / vtable / guard / thunk symbols.
  game-undef   a game name with a known original address that nothing defines natively (cl emitted it; clang does
               not: an implicit member, or a definition the decomp has only under a cl-only #if).
  unknown      none of the above.
Duplicates: an external strong definition in more than one game object (or game object and port/game shim).

Writes <out>/undefined.tsv, duplicates.tsv, by_unit.tsv, alias_classes.tsv (per class: for class unification),
summary.txt (also printed). Default <out> = <build dir>/link_report.
Needs: nm, c++filt; llvm-undname for MSVC names (Homebrew llvm on macOS: found automatically). Without it (the
Linux PC) the MSVC names come from <audit>/msvc_demangled.tsv, which a run with llvm-undname writes when given
--write-msvc-table (copy the audit folder with it).
--audit: a decomp data_audit.py output folder with names_cur.json and aliases.tsv (default: the newest
<decomp>/build/*/data*/ that has both; without one, this repository's published link data, port/win32/link: its
aliases.tsv and msvc_demangled.tsv, made by the decomp's scripts/publish/export.sh linkdata for src/ and include/,
so a build of this repository's own src/ needs no decomp checkout. names_cur.json is optional: without it only the
labels of non-alias rows change, "game-undef" reads "unknown"; the bridge is the same).
"""
import collections, glob, json, os, re, shlex, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))

DARWIN = sys.platform == 'darwin'
COFF = False

PLATFORM = {
    'win32': '''AdjustWindowRect ChangeDisplaySettingsA ClientToScreen CoInitializeEx CoUninitialize CreateDirectoryA
        CreateMutexA CreateWindowExA DefWindowProcA DestroyWindow DispatchMessageA EnumDisplaySettingsA FreeLibrary
        GetActiveWindow GetDC GetDesktopWindow GetDeviceCaps GetDiskFreeSpaceExA GetFileAttributesA GetModuleHandleA
        GetStockObject GetSystemTime IsIconic LoadCursorA LoadIconA LoadLibraryA MessageBoxA PeekMessageA
        PostQuitMessage QueryPerformanceCounter QueryPerformanceFrequency RegisterClassExA ReleaseDC ReleaseMutex
        SHGetSpecialFolderPathA SetRect SetWindowPos ShowCursor ShowWindow Sleep SystemParametersInfoA
        TranslateMessage WaitForSingleObject CloseHandle CreateThread GetProcAddress GetCursorPos ScreenToClient
        GetClientRect GetWindowRect SetCursorPos GetTickCount OutputDebugStringA GetLastError CreateFileA ReadFile
        WriteFile FindFirstFileA FindNextFileA FindClose DeleteFileA GetKeyState GetAsyncKeyState MoveWindow
        SetForegroundWindow SetFocus UpdateWindow SetWindowTextA GetSystemMetrics EnumDisplayDevicesA
        GetVersionExA GlobalMemoryStatus'''.split(),
    'wgl': '''ChoosePixelFormat SetPixelFormat SwapBuffers DescribePixelFormat wglCreateContext wglDeleteContext
        wglGetProcAddress wglMakeCurrent wglGetCurrentDC wglGetCurrentContext'''.split(),
    'dinput': '''DirectInput8Create GUID_ConstantForce GUID_Damper GUID_SawtoothDown GUID_SawtoothUp GUID_Sine
        GUID_Spring GUID_Square GUID_Triangle GUID_XAxis GUID_YAxis GUID_ZAxis GUID_SysKeyboard GUID_SysMouse
        IID_IDirectInput8A c_dfDIJoystick c_dfDIJoystick2 c_dfDIKeyboard c_dfDIMouse c_dfDIMouse2'''.split(),
    'winsock': 'WSACleanup WSAStartup gethostname htonl htons ntohl ntohs inet_addr inet_ntoa gethostbyname'.split(),
    'winmm': 'timeGetTime timeBeginPeriod timeEndPeriod'.split(),
    'glu': 'gluBuild2DMipmaps gluDeleteQuadric gluNewQuadric gluPerspective gluSphere gluLookAt gluOrtho2D'.split(),
}
PLATFORM_OF = {n: k for k, v in PLATFORM.items() for n in v}
CL_ONLY = {'pmr_strlcpy'} | {f'g_{a:06X}' for a in (0x8693E8, 0x8693EC, 0x8693F0, 0x8694CC, 0x8694D0, 0x8694D4,
                                                      0x8694D8, 0x8694DC, 0x8694E4, 0x8694E8, 0x8694F0, 0x869500,
                                                      0x869504, 0x869508, 0x869548)}
PACK_RE = re.compile(r'^(DataPack_Base|DataPack|UpdatePointers|LoadQuadPack|ReleaseQuadPack|RefreshQuadPackPtrs|'
                     r'QuadPack|DataChunk)\b')


def tool(*names):
    for n in names:
        p = shutil.which(n)
        if p:
            return p
        for d in ('/opt/homebrew/opt/llvm/bin', '/usr/local/opt/llvm/bin', '/usr/lib/llvm/bin'):
            if os.path.exists(os.path.join(d, n)):
                return os.path.join(d, n)
    return None


def run(cmd, **kw):
    return subprocess.run(cmd, capture_output=True, text=True, errors='replace', **kw)


def nm_symbols(path):
    """[(name, kind)] of external symbols: kind U (undefined), T (strong definition), W (weak / common / coalesced)."""
    out = []
    if DARWIN:
        r = run(['nm', '-gm', path])
        for line in r.stdout.splitlines():
            if not line.strip() or line.endswith(':'):
                continue
            name = line.rsplit(' ', 1)[-1]
            if name.startswith('_'):
                name = name[1:]
            if '(undefined)' in line:
                out.append((name, 'U'))
            elif 'weak' in line or '(common)' in line:
                out.append((name, 'W'))
            else:
                out.append((name, 'T'))
    else:
        r = run([tool('llvm-nm') if COFF else 'nm', '-g', '-P', path], check=True)
        for line in r.stdout.splitlines():
            p = line.split()
            if len(p) < 2 or p[0].endswith(':'):
                continue
            k = p[1]
            out.append((p[0], 'U' if k in 'Uw' else 'W' if k in 'WVuC' else 'T'))
    return out


def demangle_itanium(names):
    cf = tool('llvm-cxxfilt', 'c++filt') if COFF else tool('c++filt', 'llvm-cxxfilt')
    r = run([cf], input='\n'.join(names) + '\n')
    d = r.stdout.splitlines()
    return dict(zip(names, d)) if len(d) == len(names) else {n: n for n in names}


def demangle_msvc(names, table=None):
    """MSVC names demangled by llvm-undname; where it is not installed (the Linux PC), from <audit>/msvc_demangled.tsv
    (written next to the audit by a run that had llvm-undname: --write-msvc-table)."""
    und = tool('llvm-undname')
    if not und:
        if table and os.path.exists(table):
            return dict(l.rstrip('\n').split('\t', 1) for l in open(table, encoding='utf-8') if '\t' in l)
        return {}
    blob = run([und], input='\n'.join(names) + '\n').stdout
    res = {}
    for chunk in blob.split('\n\n'):
        ls = chunk.strip().splitlines()
        if len(ls) >= 2:
            res[ls[0]] = ls[1]
    return res


def qual(d):
    """'Scope::Name' of a demangled C++ name (no parameters, return type, access or calling convention)."""
    d = re.sub(r'^(public|private|protected): ', '', d)
    d = re.sub(r'^(static |virtual )+', '', d)
    d = re.sub(r'\b__(thiscall|cdecl|stdcall|fastcall|ptr64)\b', ' ', d)
    i, depth = 0, 0
    for i, ch in enumerate(d):   # the parameter list starts at the first '(' outside template arguments
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch == '(' and depth == 0 and not d[i:].startswith('(anonymous'):
            break
    else:
        i = len(d)
    head = d[:i].strip()
    depth, cut = 0, 0
    for k, ch in enumerate(head):
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif ch == ' ' and depth == 0 and not head[k + 1:].startswith(('*', '&')) and head[k - 1] != ',':
            cut = k + 1
    q = head[cut:].strip().lstrip('*&').strip()
    q = q.replace("`anonymous namespace'::", '(anonymous namespace)::')
    q = re.sub(r'\b(struct|class|union|enum) ', '', q)          # MSVC spells template arguments' kinds
    q = re.sub(r'\bunsigned __int64\b', 'unsigned long long', q)
    q = re.sub(r'\b__int64\b', 'long long', q)
    q = re.sub(r' +([*&])', r'\1', q)                          # "NetSession *" (MSVC) / "NetSession*" (Itanium)
    q = re.sub(r',(?=\S)', ', ', q)
    return re.sub(r'\s+', ' ', q)


def params(d):
    i = d.find('(')
    return d[i:] if i >= 0 else ''


def scope_of(q):
    depth, last = 0, -1
    for k in range(len(q) - 1):
        ch = q[k]
        if ch == '<':
            depth += 1
        elif ch == '>':
            depth -= 1
        elif depth == 0 and q[k:k + 2] == '::':
            last = k
    return q[:last] if last >= 0 else ''


def find_audit(decomp):
    best = None
    for d in glob.glob(os.path.join(decomp, 'build', '*', 'data*')) + glob.glob(os.path.join(decomp, 'build', '*', '*', 'data*')):
        a, n = os.path.join(d, 'aliases.tsv'), os.path.join(d, 'names_cur.json')
        if os.path.exists(a) and os.path.exists(n):
            t = os.path.getmtime(a)
            if not best or t > best[0]:
                best = (t, d)
    if best:
        return best[1]
    pub = os.path.join(HERE, 'win32', 'link')     # the published link data (export.sh linkdata)
    return pub if os.path.exists(os.path.join(pub, 'aliases.tsv')) else None


def main():
    global DARWIN, COFF
    args = sys.argv[1:]
    opt = {}
    for k in ('--audit', '--out', '--label'):
        if k in args:
            i = args.index(k); opt[k] = args[i + 1]; del args[i:i + 2]
    bridge = '--bridge' in args
    if bridge:
        args.remove('--bridge')
    if '--write-msvc-table' in args:
        args.remove('--write-msvc-table')
    if len(args) != 1:
        sys.exit(__doc__)
    bdir = os.path.abspath(args[0])
    out = os.path.abspath(opt.get('--out', os.path.join(bdir, 'link_report')))
    os.makedirs(out, exist_ok=True)
    info = {}
    for line in open(os.path.join(bdir, 'pmr_game_link.txt')):
        k, _, v = line.rstrip('\n').partition('\t')
        info[k] = [x for x in v.split('\t') if x]
    COFF = info['system'][0].startswith('Windows')
    if COFF and not tool('llvm-nm'):
        sys.exit('Windows link report requires llvm-nm')
    DARWIN = info['system'][0].startswith('Darwin')
    objs = info['objects']
    extra = info.get('extra_objects', [])
    decomp = info['decomp'][0]
    game_src = info['game_src'][0]
    tree = dict(l.rstrip('\n').split('\t', 1) for l in open(os.path.join(game_src, 'tree.txt')))
    unit_of = {}
    for o in objs:
        rel = o.split('/game_src/tree/', 1)[-1]
        unit_of[o] = re.sub(r'\.o(bj)?$', '', rel)
    have = [o for o in objs if os.path.exists(o)]
    failed = sorted(unit_of[o] for o in objs if not os.path.exists(o))

    # --- symbols of the game objects, the extra objects and the shims
    defs = collections.defaultdict(list)      # name -> [(where, kind)]
    undef = collections.defaultdict(set)      # name -> {unit}
    obj_of = {}                               # unit -> object path
    bdir_bridge = os.path.join(bdir, 'game_bridge')
    weakened = set()                          # (object, name) the bridge made weak: still counted as duplicates
    if os.path.exists(os.path.join(bdir_bridge, 'weaken.txt')):
        for l in open(os.path.join(bdir_bridge, 'weaken.txt')):
            p = l.rstrip('\n').split('\t')
            if len(p) == 2:
                weakened.add((p[0], p[1]))
    for o in have + [e for e in extra if os.path.exists(e)]:
        where = unit_of.get(o, 'extra:' + os.path.basename(o))
        obj_of[where] = o
        for n, k in nm_symbols(o):
            if k == 'U':
                undef[n].add(where)
            else:
                defs[n].append((where, 'T' if (o, n) in weakened else k))
    libdefs = collections.defaultdict(list)
    for lib in sorted(glob.glob(os.path.join(bdir, 'lib*.a'))):
        if os.path.basename(lib).startswith('libpmr_game_shims'):
            for n, k in nm_symbols(lib):
                if k != 'U':
                    defs[n].append(('shim', k))
        else:
            for n, k in nm_symbols(lib):
                if k != 'U':
                    libdefs[n].append(os.path.basename(lib))

    # --- the real link: which names nothing (game, enhancement libraries, system libraries) defines
    lt = os.path.join(bdir, 'CMakeFiles', 'pmr_game.dir', 'link.txt')
    linker_names = None
    nolib = []
    if COFF and not os.path.exists(lt):
        sys.exit('Windows link report needs CMake Unix Makefiles')
    if os.path.exists(lt):
        # CMake's MinGW makefiles archive the game units before invoking the linker.
        # Use the objects directly for the trial so no stale archive or bridge is included.
        if COFF:
            driver = shlex.split(open(lt).read().splitlines()[-1])[0]
            cmd = [driver, '-static', '-o', 'trial.exe', '-Wl,--error-limit=0']
            cmd += have + extra + ['@CMakeFiles/pmr_game.dir/linkLibs.rsp']
        else:
            cmd = shlex.split(open(lt).read())
        okset = {o for o in have + extra if os.path.exists(o)}
        okset |= {os.path.relpath(o, bdir) for o in okset}
        cmd = [c for c in cmd if not re.search(r'\.o(bj)?$', c) or c in okset]
        nolib = [c for c in cmd if c.endswith('.a') and not os.path.exists(os.path.join(bdir, c))]
        # without the bridge (its objects and its alias options: -Xlinker pairs, -Wl, forms, a linker script)
        keep = []
        for c in cmd:
            if c in nolib:
                continue
            if 'game_bridge' in c:
                while keep and keep[-1] in ('-Xlinker', '-alias_list'):
                    keep.pop()
                continue
            keep.append(c)
        cmd = keep
        i = cmd.index('-o')
        cmd[i + 1] = os.path.join(out, 'pmr_game.trial')
        if not DARWIN:
            cmd.append('-Wl,--no-demangle')
        r = run(cmd, cwd=bdir)
        open(os.path.join(out, 'link.txt'), 'w').write(r.stdout + r.stderr)
        linker_names = set()
        for line in (r.stdout + r.stderr).splitlines():
            m = re.match(r'^  "(.*)", referenced from:$', line) or re.search(r"undefined reference to [`'](.*)'$", line)
            if COFF:
                m = re.search(r'undefined symbol: (.+)$', line)
            if m:
                linker_names.add(m.group(1))
        if COFF and r.returncode and (not linker_names or any(
                'ld.lld: error:' in line and 'undefined symbol:' not in line for line in r.stderr.splitlines())):
            sys.exit('Windows trial link failed (see link_report/link.txt)')
        if r.returncode == 0:
            linker_names = set()
    missing = {n: u for n, u in undef.items() if n not in defs and n not in libdefs}
    if linker_names is not None:
        dm = demangle_itanium(sorted(missing))
        def at_link(n):
            return (n in linker_names or '_' + n in linker_names or dm.get(n, n) in linker_names)
        system = sorted(n for n in missing if not at_link(n))
        missing = {n: u for n, u in missing.items() if at_link(n)}
    else:
        system = []
    dm = demangle_itanium(sorted(missing))

    # --- what the matching build knows: MSVC names -> address, alias pairs
    audit = opt.get('--audit') or find_audit(decomp)
    names, alias = {}, {}
    if audit:
        nc = os.path.join(audit, 'names_cur.json')
        names = json.load(open(nc)) if os.path.exists(nc) else {}
        for l in open(os.path.join(audit, 'aliases.tsv')).readlines()[1:]:
            p = l.rstrip('\n').split('\t')
            if len(p) >= 3:
                alias[p[0]] = (p[1], p[2])
        # a name the matching build only uses (a vtable slot of a class whose functions are defined under views'
        # names: d3v_things.h's Thing_PMR_Kart, emitted by Game.cpp) is known by its alias's address
        for k, (a, _) in alias.items():
            if k not in names and re.match(r'^[0-9A-Fa-f]{8}$', a):
                names[k] = int(a, 16)
    table = os.path.join(audit, 'msvc_demangled.tsv') if audit else None
    msv = demangle_msvc(sorted(set(names) | {v[1] for v in alias.values()}), table)
    if '--write-msvc-table' in sys.argv and table and msv:
        with open(table, 'w', encoding='utf-8') as f:
            for k in sorted(msv):
                f.write(f'{k}\t{msv[k]}\n')
    by_q = collections.defaultdict(list)          # qual -> [msvc name]
    c_names = {}
    for n in names:
        if n.startswith('?'):
            if n in msv:
                by_q[qual(msv[n])].append(n)
        else:
            c_names[re.sub(r'@\d+$', '', n.lstrip('_'))] = n
    native_q = collections.defaultdict(set)       # qual -> {mangled} of native definitions
    all_def = list(defs) + list(libdefs)
    ddm = demangle_itanium([n for n in all_def if n.startswith('_Z')])
    for n in all_def:
        native_q[qual(ddm[n]) if n in ddm else n].add(n)
    vt_classes = {ddm[n][len('vtable for '):] for n in defs if n in ddm and ddm[n].startswith('vtable for ')}

    rows = []
    bridge_alias = {}                             # undefined name -> (msvc used name, msvc defined name)
    bridge_sig = {}                               # undefined name -> qualified name natively defined with other types
    for n in sorted(missing):
        d = dm.get(n, n)
        cxx = n.startswith('_Z')
        q = qual(d) if cxx else n
        base = q.rsplit('::', 1)[-1]
        cat, detail = 'unknown', ''
        if not cxx and n in CL_ONLY or q in CL_ONLY:
            cat = 'cl-only'
        elif base in PLATFORM_OF and not cxx:
            cat, detail = 'platform', PLATFORM_OF[base]
        elif base.startswith('FSOUND_'):
            cat = 'fmod'
        elif base.startswith('Sdk') and scope_of(q) == '':
            cat = 'rtime'
        elif PACK_RE.match(q):
            cat = 'pack'
        elif cxx and re.match(r'^(vtable|typeinfo|VTT|construction vtable|guard variable|(non-)?virtual thunk|'
                              r'covariant return thunk) ', d):
            cat, detail = 'itanium', d.split(' for ')[0] if ' for ' in d else d.split(' to ')[0]
        else:
            ms = by_q.get(q, []) if cxx else ([c_names[q]] if q in c_names else [])
            al = [m for m in ms if m in alias]
            if len(al) > 1:
                # an overloaded name: the cl name with the same parameter types, else with as many parameters
                # (Thing_PMR_Kart_Manager::CreateLocalKart's 2- and 4-argument forms are different functions)
                want = norm_params(d)
                al = ([m for m in al if norm_params(msv.get(m, '')) == want]
                      or [m for m in al if want is not None and len(norm_params(msv.get(m, '')) or []) == len(want)]
                      or al)
            other = native_q.get(q, set()) - {n}
            if al:
                cat, detail = 'alias', alias[al[0]][0] + ' ' + (msv.get(alias[al[0]][1], alias[al[0]][1]))
                bridge_alias[n] = (al[0], alias[al[0]][1])
            elif other:
                cat = 'signature'
                bridge_sig[n] = q
                detail = ' / '.join(sorted(ddm.get(o, o) for o in other))[:300]
            elif ms:
                cat = 'itanium' if '<' in q else 'game-undef'
                detail = ('template ' if '<' in q else '') + '%08X' % names[ms[0]]
            elif '<' in q:
                cat, detail = 'itanium', 'template'
            elif scope_of(q) in vt_classes:
                cat, detail = 'itanium', 'virtual slot of a local view (vtable emitted here)'
        units = sorted(missing[n])
        rows.append((n, d, cat, detail, len(units), ' '.join(units[:6])))

    # --- duplicates: strong external definitions in two or more places
    dups = []
    for n, ws in sorted(defs.items()):
        strong = sorted({w for w, k in ws if k == 'T'})
        if len(strong) > 1:
            dups.append((n, ' '.join(strong), 'game'))
        elif strong and n in libdefs and not n.startswith(('_ZTV', '_ZTI', '_ZTS')):
            dups.append((n, strong[0] + ' / ' + ' '.join(sorted(set(libdefs[n]))), 'game+library'))
    ddm2 = demangle_itanium([d[0] for d in dups])

    # --- write
    with open(os.path.join(out, 'undefined.tsv'), 'w') as f:
        f.write('symbol\tdemangled\tclass\tdetail\tunits\treferenced_by\n')
        for r in rows:
            f.write('\t'.join(map(str, r)) + '\n')
    with open(os.path.join(out, 'duplicates.tsv'), 'w') as f:
        f.write('symbol\tdemangled\tdefined_in\tkind\n')
        for n, w, k in dups:
            f.write(f'{n}\t{ddm2.get(n, n)}\t{w}\t{k}\n')
    byunit = collections.defaultdict(collections.Counter)
    for r in rows:
        for u in missing[r[0]]:
            byunit[u][r[2]] += 1
    with open(os.path.join(out, 'by_unit.tsv'), 'w') as f:
        cats = sorted({r[2] for r in rows})
        f.write('unit\ttotal\t' + '\t'.join(cats) + '\n')
        for u, c in sorted(byunit.items(), key=lambda x: -sum(x[1].values())):
            f.write(f'{u}\t{sum(c.values())}\t' + '\t'.join(str(c[k]) for k in cats) + '\n')
    cls = collections.Counter()
    for r in rows:
        if r[2] == 'alias':
            cls[scope_of(qual(r[1])) or '(global)'] += 1
    with open(os.path.join(out, 'alias_classes.tsv'), 'w') as f:
        f.write('class\talias_names\n')
        for k, v in cls.most_common():
            f.write(f'{k}\t{v}\n')
    c = collections.Counter(r[2] for r in rows)
    order = ['alias', 'platform', 'fmod', 'cl-only', 'pack', 'rtime', 'signature', 'itanium', 'game-undef', 'unknown']
    lines = [f"pmr_game link report{(' (' + opt['--label'] + ')') if '--label' in opt else ''}",
             f"decomp {tree.get('decomp')}, hooks: {tree.get('hooks')}; {info.get('compiler', [''])[0]}, "
             f"{info.get('system', [''])[0]}",
             f"units {tree.get('units')} (left out {tree.get('left_out')}), objects {len(have)}, "
             f"compile failures {len(failed)}" + (': ' + ', '.join(failed) if failed else ''),
             f"bring-up fixups (game_tree.py --fixups) in: {tree.get('fixups', 'none')}",
             (f"libraries not built (left out of the trial link): {' '.join(nolib)}" if nolib else 'libraries: all built'),
             f"alias / name table: {audit or 'none found (alias / game-undef not separated)'}",
             f"undefined at link: {len(rows)}   (names the system libraries give: {len(system)})",
             f"duplicate definitions: {sum(1 for d in dups if d[2] == 'game')} in game objects, "
             f"{sum(1 for d in dups if d[2] != 'game')} game object + enhancement library", '']
    for k in order + sorted(set(c) - set(order)):
        if c[k]:
            lines.append(f'{c[k]:7}  {k}')
    sub = collections.Counter(r[3] for r in rows if r[2] in ('platform', 'itanium'))
    if sub:
        lines += ['', 'platform / itanium by kind:'] + [f'{v:7}  {k}' for k, v in sub.most_common(12)]
    lines += ['', 'alias names by class (top 15; alias_classes.tsv):'] + [f'{v:7}  {k}' for k, v in cls.most_common(15)]
    lines += ['', 'units with the most non-alias undefined names (by_unit.tsv):']
    nonal = sorted(byunit.items(), key=lambda x: -(sum(x[1].values()) - x[1]['alias']))[:12]
    lines += [f"{sum(cc.values()) - cc['alias']:7}  {u}" for u, cc in nonal]
    if bridge:
        c_decls = c_declarations(rows, missing, os.path.join(game_src, 'tree'))
        lines += [''] + write_bridge(bdir_bridge, rows, dm, bridge_alias, msv, native_q, defs, ddm, dups, obj_of, bridge_sig,
                                     c_decls)
    s = '\n'.join(lines) + '\n'
    open(os.path.join(out, 'summary.txt'), 'w').write(s)
    print(s)


# ---------------------------------------------------------------------------------------------------------------
# The bring-up bridge (--bridge): what lets pmr_game link while the list above is not empty. Never a fix: every
# bridged name stays in the report. Written to <build>/game_bridge/, picked up by game.cmake (PMR_GAME_BRIDGE):
#   aliases.txt / aliases.ld  an alias name -> its definition, only where the two signatures pass the same
#                             registers on x86_64 / arm64 (param_classes); the 32-bit /ALTERNATENAME bridge is not
#                             safe on 64-bit in general
#   bridge.cpp                every other undefined name: a function that stops the game with the name and its
#                             class (pmr_game_trap), a zeroed data block, or a vtable of traps
#   weaken.txt                duplicate definitions made weak in all objects but one (llvm-objcopy, PRE_LINK)
#   bridge.cmake              the CMake side

def c_declarations(rows, missing, tree):
    """C-linkage names (no types in the symbol): the parameter list the calling units declare them with
    (`extern "C" <ret> name(<params>)`), as a pseudo-demangled "name(type, ...)" when every declaration agrees on the
    parameter classes; the bridge then checks those types as it does a C++ caller's."""
    fix = [(r'\bu32\b', 'unsigned int'), (r'\bu16\b', 'unsigned short'), (r'\bu8\b', 'unsigned char'),
           (r'\bs32\b', 'int'), (r'\bs16\b', 'short'), (r'\bs8\b', 'signed char')]
    out = {}
    for r in rows:
        n = r[0]
        if n.startswith('_Z') or r[2] != 'alias':
            continue
        name = n
        pat = re.compile(r'extern\s+"C"[^;{}()]*?\b' + re.escape(name) + r'\s*\(([^()]*)\)')
        seen = set()
        for u in missing.get(n, ()):
            try:
                src = open(os.path.join(tree, u), encoding='latin-1').read()
            except OSError:
                continue
            for m in pat.finditer(src):
                types = []
                for prm in [x.strip() for x in m.group(1).split(',')] if m.group(1).strip() else []:
                    prm = re.sub(r'=.*$', '', prm).strip()
                    w = re.match(r'^(.*?[\s*&])\s*([A-Za-z_]\w*)$', prm)
                    ty = w.group(1).strip() if w and w.group(1).strip() not in ('', 'const', 'unsigned', 'signed') \
                        else prm
                    for a, b in fix:
                        ty = re.sub(a, b, ty)
                    types.append(ty)
                seen.add(tuple(types) if types != ['void'] else ())
        if seen and len(set(tuple(param_class(x) for x in s) for s in seen)) == 1:
            out[n] = name + '(' + ', '.join(next(iter(seen))) + ')'
    return out


def split_params(d):
    """The top-level parameter types of a demangled function name, or None for a variable."""
    j = d.find('operator()(')
    i = d.find('(', j + len('operator()')) if j >= 0 else d.find('(')   # operator(): the parameters follow its "()"
    if i < 0 or d.startswith(('vtable for', 'typeinfo')):
        return None
    depth, cur, outp = 0, '', []
    for ch in d[i + 1:]:
        if ch in '<(':
            depth += 1
        elif ch in '>)':
            if depth == 0:
                break
            depth -= 1
        if ch == ',' and depth == 0:
            outp.append(cur.strip()); cur = ''
        else:
            cur += ch
    if cur.strip():
        outp.append(cur.strip())
    return [] if outp == ['void'] else outp


def param_class(t):
    t = re.sub(r'\b(const|volatile|struct|class|union|enum)\b', '', t).strip()
    if t.endswith(('*', '&')) or '(*)' in t or t in ('long', 'unsigned long', 'long long', 'unsigned long long',
                                                     'long long int', 'std::nullptr_t'):
        return 'p'
    if t == 'float':
        return 'f'
    if t in ('double', 'long double'):
        return 'd'
    if t in ('int', 'unsigned int', 'wchar_t'):
        return 'i'
    if t in ('bool', 'char', 'signed char', 'unsigned char', 'short', 'unsigned short', 'char16_t'):
        # the caller extends a narrow argument to 32 bits (Apple arm64 rule; clang relies on it on x86_64 too), so a
        # callee taking a char after a caller passed an int reads the int's high bits: only the same type matches
        return 'n:' + ('char' if t == 'signed char' else t)
    if t == '...':
        return 'V'
    return 'S:' + t   # a class or enum by value: the same type only


_BYTYPE = None


def bytypes():
    """game_bytype.tsv (game_bytype.py): type -> [(kind, size, class)] of every by-value enum / record type of the
    game's functions, from the declarations the game is compiled from."""
    global _BYTYPE
    if _BYTYPE is None:
        _BYTYPE = {}
        path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'game_bytype.tsv')
        if os.path.exists(path):
            for line in open(path):
                if line.startswith(('#', 'type\t')) or not line.strip():
                    continue
                c = line.rstrip('\n').split('\t')
                _BYTYPE[re.sub(r'\s+', ' ', c[0]).strip()] = list(zip(c[1].split('|'), c[2].split('|'), c[3].split('|')))
    return _BYTYPE


NARROW_SIZE = {'bool': 1, 'char': 1, 'unsigned char': 1, 'short': 2, 'unsigned short': 2, 'char16_t': 2}


def byvalue_int(c, other=None):
    """None when the by-value named type of param class c ('S:<type>') passes exactly like an int natively: an enum
    of 4 bytes, or a trivial all-INTEGER record of 4 bytes (one 32-bit register, x86-64 SysV and arm64), in every
    definition game_bytype.tsv lists; else the reason it does not (a class passed by hidden reference, a record of 8
    bytes that fills a 64-bit register, a record in memory, a narrow record or enum the caller does not extend, a
    type the list does not know). The demangled name alone does not tell an enum from a class.
    other: the param class on the other side of a converting wrapper. A trivial all-INTEGER record of 1 or 2 bytes
    is accepted against a narrow integer no wider than it (bool / char / short): the wrapper takes the register as an
    int and its cast to the narrow type keeps exactly the record's bytes."""
    t = c[2:].strip()
    vs = bytypes().get(t)
    if not vs:
        return f'{t}: by-value type not in game_bytype.tsv (regenerate it: game_bytype.py)'
    nz = NARROW_SIZE.get(other[2:], 99) if other and other.startswith('n:') else 99
    # a typedef (an extern "C" declaration's parameter as written) counts as the type it names
    bad = [v for v in vs if not ((v[0].replace('typedef ', '') in ('enum', 'int') and v[1] == '4') or
                                 (v[0].replace('typedef ', '') == 'record' and v[2] == 'I' and
                                  (v[1] == '4' or nz <= int(v[1]) < 4)))]
    if not bad:
        return None
    k, z, cl = bad[0]
    what = {'R': 'passed by hidden reference (copy constructor / destructor)', 'M': 'passed in memory (> 16 bytes)',
            'E': 'empty (passed in no register)'}.get(
        cl, f'{z} bytes ({cl})')
    return f'{t}: by-value {k}, {what}'


def byvalue_problems(used_d, def_d, used_m=None, def_m=None):
    """The reasons a by-value named type keeps the two declarations from being bridged as integers: every 'S:'
    argument that differs from the other side's and does not pass like an int (byvalue_int)."""
    pu, pd = split_params(used_d), split_params(def_d)
    if pu is None or pd is None:
        return []
    cu, cd = [param_class(t) for t in pu], [param_class(t) for t in pd]
    out = []
    for a, b in zip(cu, cd):
        if a == b:
            continue
        for x, y in ((a, b), (b, a)):
            if x.startswith('S:'):
                w = byvalue_int(x, y)
                if w and w not in out:
                    out.append(w)
    return out


def msvc_shape(m):
    """(is_member, return class) of an MSVC demangled function name; return class f / d / v / x."""
    if not m:
        return None, None
    member = '__thiscall' in m and 'static ' not in m
    head = m.split('(')[0]
    head = re.sub(r'^(public|private|protected): ', '', head)
    head = re.sub(r'^(static |virtual )+', '', head)
    ret = head.split('__')[0].strip()
    rc = 'v' if ret == 'void' else 'f' if ret == 'float' else 'd' if ret == 'double' else 'x'
    return member, rc


def msvc_ret_class(m):
    """The return type of an MSVC demangled function name as a param_class() class ('v', 'f', 'd', 'i', 'p',
    'n:<narrow>', 'S:<named type by value>'), or None without a name. The Itanium names carry no return type, so the
    MSVC names of the alias table are where a by-value return shows."""
    if not m:
        return None
    head = m.split('(')[0]
    head = re.sub(r'^(public|private|protected): ', '', head)
    head = re.sub(r'^(static |virtual )+', '', head)
    ret = re.split(r'\s__(?:thiscall|cdecl|stdcall|fastcall|clrcall)\b', ' ' + head)[0].strip()
    if not ret or ret == 'void':
        return 'v'
    ret = re.sub(r'\bunsigned __int64\b', 'unsigned long long', ret)
    ret = re.sub(r'\b__int64\b', 'long long', ret)
    ret = re.sub(r'\s+', ' ', re.sub(r'\b(struct|class|union|enum)\b', '', ret)).strip()
    ret = re.sub(r'\s*([<>,*&])\s*', lambda x: x.group(1) + (' ' if x.group(1) == ',' else ''), ret)
    return param_class(ret)


def byvalue_return_problem(used_m, def_m):
    """The reason two declarations' returns keep them from being bridged, by the arguments' rule (byvalue_int): a
    by-value named type returned on one side and anything else on the other passes the same register only when
    game_bytype.tsv proves it a 4-byte enum / integer record and the other side returns an int (or such a type, or
    nothing). A record returned through a hidden result pointer (x86-64 rdi, arm64 x8), in two registers or in a float
    register is never an int; None when the returns are the same type or neither is a named type."""
    ru, rd = msvc_ret_class(used_m), msvc_ret_class(def_m)
    if ru is None or rd is None or ru == rd:
        return None
    for x, y in ((ru, rd), (rd, ru)):
        if x.startswith('S:'):
            w = byvalue_int(x)
            if w:
                return 'return ' + w
            if not (y in ('i', 'v') or (y.startswith('S:') and not byvalue_int(y))):
                return f'return {x[2:].strip()} (a 4-byte integer type) against {y}'
    return None


def compatible(used_d, def_d, used_m, def_m):
    pu, pd = split_params(used_d), split_params(def_d)
    if pu is None and pd == [] and not used_d.startswith(('g_', '_g_')):
        return True       # a C-linkage declaration (no types in the name) of a function that takes no arguments
    if pu is None or pd is None:
        return (pu is None) == (pd is None)       # variable -> variable
    cu, cd = [param_class(t) for t in pu], [param_class(t) for t in pd]
    mu, ru = msvc_shape(used_m)
    md, rd = msvc_shape(def_m)
    if mu is not None and md is not None and mu != md:
        # a member and a free function (COMDAT folding: Thing_Base::Draw_Internal and a free function share the
        # bytes of `return 1`): `this` is the first pointer argument
        if not mu and md and not pu and not pd:
            # a free function without arguments folded with a member without arguments: on x86-32 the free
            # function's ecx is garbage, so the shared body cannot read `this`; natively an alias is safe
            return not (ru and rd and ru != rd and 'v' not in (ru, rd))
        cu = (['p'] if mu else []) + cu
        cd = (['p'] if md else []) + cd
    if len(cu) < len(cd):
        return False      # the callee would read arguments the caller never set
    # more arguments than the definition takes: the callee ignores the extra registers / stack words
    for a, b in zip(cu, cd):
        if a == b:
            continue
        # an enum by value passes like an int, and so does a trivial all-INTEGER record of 4 bytes; the demangled
        # name does not tell them from a class, so game_bytype.tsv (generated from the declarations) decides. A named
        # type against a pointer / float / another named type is never compatible.
        if (a.startswith('S:') and b == 'i' and not byvalue_int(a)) or (b.startswith('S:') and a == 'i' and not byvalue_int(b)):
            continue
        return False
    if ru and rd and ru != rd and 'v' not in (ru, rd):
        return False
    if byvalue_return_problem(used_m, def_m):
        return False      # a record returned by value against another return (by the arguments' rule)
    return True


def norm_params(d):
    p = split_params(re.sub(r'\b__(thiscall|cdecl|stdcall|fastcall|ptr64)\b', '', d))
    if p is None:
        return None
    outp = []
    for t in p:
        t = re.sub(r'\b(struct|class|union|enum)\b', '', t)
        t = re.sub(r'\bunsigned __int64\b', 'unsigned long long', t)
        t = re.sub(r'\b__int64\b', 'long long', t)
        t = re.sub(r'\s+', ' ', t).strip()
        t = re.sub(r' ?([*&]) ?', r'\1', t).replace(' const', 'const').replace('const ', 'const')
        outp.append(t)
    return outp


def ctype(c):
    return {'p': 'void*', 'i': 'int', 'f': 'float', 'd': 'double'}.get(c) or (c[2:] if c.startswith('n:') else None)


def wrapper_plan(used_d, def_d, used_m, def_m):
    """A converting wrapper where the two signatures differ only in narrow integer vs int (or enum) arguments:
    (return C type, caller's C types, callee's C types), or None."""
    pu, pd = split_params(used_d), split_params(def_d)
    if pu is None or pd is None:
        return None
    cu, cd = [param_class(t) for t in pu], [param_class(t) for t in pd]
    mu, ru = msvc_shape(used_m)
    md, rd = msvc_shape(def_m)
    if mu is None or md is None:
        return None
    cu = (['p'] if mu else []) + cu
    cd = (['p'] if md else []) + cd
    if len(cu) < len(cd):
        return None
    cu = cu[:len(cd)]
    for a, b in zip(cu, cd):
        if a == b:
            continue
        if (a.startswith('S:') and byvalue_int(a, b)) or (b.startswith('S:') and byvalue_int(b, a)):
            return None   # a class / record / unknown type by value: never through an int (write_bridge says why)
        ints = ('i', 'n:')
        a2 = 'i' if a.startswith('S:') else a
        b2 = 'i' if b.startswith('S:') else b
        if not (a2.startswith(ints) and b2.startswith(ints)):
            return None
    tu = [ctype('i' if a.startswith('S:') else a) for a in cu]
    td = [ctype('i' if b.startswith('S:') else b) for b in cd]
    if None in tu or None in td:
        return None
    r = rd if rd == ru else ('v' if 'v' in (ru, rd) else None)
    if r is None:
        return None
    if byvalue_return_problem(used_m, def_m) or any(
            c and c.startswith('S:') and byvalue_int(c) for c in (msvc_ret_class(used_m), msvc_ret_class(def_m))):
        return None       # a record returned by value: never through a long long (write_bridge says why)
    ret = {'v': 'void', 'f': 'float', 'd': 'double', 'x': 'long long'}[r]
    return ret, tu, td


def ctor_variant(n):
    """C1 / C2 / C3 / D0 / D1 / D2 of an Itanium constructor or destructor name, else None. Length-prefixed source
    names are skipped, so a name spelled like a variant (C47C1D0::Func_47C1D0: "...C1D0E") is not taken for one."""
    if not n.startswith('_ZN'):
        return None
    found, i = None, 3
    while i < len(n):
        m = re.match(r'\d+', n[i:])
        if m:
            i += len(m.group(0)) + int(m.group(0))
            continue
        m = re.match(r'(C[123]|D[012])E', n[i:])
        if m:
            found = m.group(1)
            i += 3
            continue
        i += 1
    return found


def write_bridge(bdir, rows, dm, bridge_alias, msv, native_q, defs, ddm, dups, obj_of, bridge_sig=None, c_decls=None):
    os.makedirs(bdir, exist_ok=True)
    pre = '_' if DARWIN else ''
    aliases, traps, data, vtables, wrappers = [], [], [], [], []
    refused = collections.Counter()
    refused_rows = []
    for r in rows:
        n, d, cat = r[0], r[1], r[2]
        if bridge_sig and n in bridge_sig and n not in bridge_alias:
            # the same function declared with other parameter types (an int for a pointer, a narrow integer): the
            # same rules as an alias; a scoped name is taken as a non-static member (the Itanium name does not say)
            q = bridge_sig[n]
            cands = sorted(x for x in native_q.get(q, set()) if x in defs and x != n)
            fake = ('public: int __thiscall ' if scope_of(q) else 'int __cdecl ') + q + '('
            ok = [x for x in cands if compatible(d, ddm.get(x, x), fake, fake)]
            if len(ok) > 1:
                v = ctor_variant(n)
                ok = [x for x in ok if ctor_variant(x) == v] if v else ok
            if len(ok) == 1:
                aliases.append((n, ok[0]))
                continue
            plan = wrapper_plan(d, ddm.get(cands[0], cands[0]), fake, fake) if len(cands) == 1 else None
            if plan:
                wrappers.append((n, cands[0], plan))
                continue
            bv = [w for x in cands for w in byvalue_problems(d, ddm.get(x, x))]
            if bv and n not in bridge_alias:
                why = 'by-value record: ' + '; '.join(dict.fromkeys(bv))
                refused[why.split(':')[0]] += 1
                refused_rows.append((n, d, why, ' | '.join(ddm.get(x, x) for x in cands)[:400]))
        if n in bridge_alias:
            used_ms, def_ms = bridge_alias[n]
            if c_decls and n in c_decls:
                d = c_decls[n]   # a C-linkage caller: the types its extern "C" declarations give
            tq = qual(msv.get(def_ms, def_ms)) if def_ms.startswith('?') else re.sub(r'@\d+$', '', def_ms.lstrip('_'))
            cands = sorted(x for x in native_q.get(tq, set()) if x in defs)
            ok = [x for x in cands if compatible(d, ddm.get(x, x), msv.get(used_ms), msv.get(def_ms))]
            if len(ok) > 1 and def_ms in msv:   # overloads: the one with the MSVC definition's parameter types
                want = norm_params(msv[def_ms])
                same = [x for x in ok if norm_params(ddm.get(x, x)) == want]
                ok = same or ok
            if len(ok) > 1:   # constructors / destructors: the same variant (complete / base / deleting)
                v = ctor_variant(n)
                ok = [x for x in ok if ctor_variant(x) == v] if v else \
                    ([x for x in ok if ctor_variant(x) == 'C1'] or ok)   # a method folded with a constructor
            if len(ok) == 1 and ctor_variant(ok[0]) in ('C1', 'C2') and not ctor_variant(n) \
                    and msvc_shape(msv.get(used_ms))[1] == 'x':
                # a method COMDAT-folded with a constructor (Vector_Base::operator()(x4) = Vector::Vector(x4)): the
                # MSVC constructor returns `this`, an Itanium one may not, so the method gets a wrapper that does
                pu = [param_class(t) for t in (split_params(d) or [])]
                tu = ['void*'] + [ctype(c) for c in pu]
                if None not in tu:
                    wrappers.append((n, ok[0], ('this', tu, tu)))
                    continue
            if len(ok) == 1:
                aliases.append((n, ok[0]))
                continue
            if not ok and cands:   # narrow / int mismatches only: a converting wrapper instead of an alias
                pick = cands
                if len(pick) > 1 and def_ms in msv:
                    want = norm_params(msv[def_ms])
                    pick = [x for x in pick if norm_params(ddm.get(x, x)) == want] or pick
                if len(pick) > 1:
                    v = ctor_variant(n)
                    pick = [x for x in pick if ctor_variant(x) == v] if v else pick
                plan = wrapper_plan(d, ddm.get(pick[0], pick[0]), msv.get(used_ms), msv.get(def_ms)) \
                    if len(pick) == 1 else None
                if plan:
                    wrappers.append((n, pick[0], plan))
                    continue
            why = 'no native definition' if not cands else 'registers differ' if not ok else 'ambiguous'
            bv = [w for x in cands for w in byvalue_problems(d, ddm.get(x, x))] if cands and not ok else []
            rp = byvalue_return_problem(msv.get(used_ms), msv.get(def_ms)) if cands and not ok else None
            if rp:
                bv.append(rp)
            elif cands and not ok and any(c and c.startswith('S:') and byvalue_int(c) for c in
                                          (msvc_ret_class(msv.get(used_ms)), msvc_ret_class(msv.get(def_ms)))):
                bv.append('return ' + '; '.join(byvalue_int(c) for c in {msvc_ret_class(msv.get(used_ms)),
                          msvc_ret_class(msv.get(def_ms))} if c and c.startswith('S:') and byvalue_int(c)) +
                          ' (no converting wrapper)')
            if bv:
                # a class / record by value against an int or another type: a bridge would pass garbage natively;
                # the caller's declaration has to name the definition (D: PMR_NATIVE_SYMBOL) or match its types
                why = 'by-value record: ' + '; '.join(dict.fromkeys(bv))
            refused[why.split(':')[0]] += 1
            refused_rows.append((n, d, why, ' | '.join(ddm.get(x, x) for x in cands)[:400]))
        if d.startswith('vtable for '):
            vtables.append((n, d, cat))
        elif (n.startswith('_Z') and split_params(d) is None) or (not n.startswith('_Z') and re.match(r'^g_', n)) \
                or re.match(r'^(typeinfo|guard variable)', d):
            data.append((n, d, cat))
        else:
            traps.append((n, d, cat))
    # duplicates: keep the definition in the unit that defines the class's constructor, weaken the others
    weaken = []
    for n, where, kind in ([] if COFF else dups):
        if kind != 'game':
            continue
        units = where.split()
        keep = units[0]
        cls = ddm.get(n, n).replace('vtable for ', '') if n.startswith('_ZTV') else None
        if cls:
            for u in units:
                o = obj_of.get(u)
                if o and any(ddm.get(x, '').startswith(cls + '::' + cls.rsplit('::', 1)[-1] + '(')
                             for x, ws in defs.items() if any(w == u for w, _ in ws)):
                    keep = u
                    break
        for u in units:
            if u != keep and u in obj_of:
                weaken.append((obj_of[u], n))
    with open(os.path.join(bdir, 'aliases_refused.tsv'), 'w') as f:
        f.write('symbol\tdemangled\twhy\tnative definitions of the alias target\n')
        for r in refused_rows:
            f.write('\t'.join(r) + '\n')
    with open(os.path.join(bdir, 'weaken.txt'), 'w') as f:
        for o, n in weaken:
            f.write(f'{o}\t{n}\n')
    with open(os.path.join(bdir, 'aliases.txt'), 'w') as f:      # ld64 -alias_list: "<target> <alias>"
        for n, t in aliases:
            f.write(f'{pre}{t} {pre}{n}\n')
    with open(os.path.join(bdir, 'aliases.ld'), 'w') as f:       # GNU ld / lld: symbol assignments
        for n, t in aliases:
            f.write(f'"{n}" = "{t}";\n' if not re.match(r'^[A-Za-z_.$][\w.$]*$', n + t) else f'{n} = {t};\n')

    def lit(x):
        return '"' + x.replace('\\', '\\\\').replace('"', '\\"') + '"'
    L = ['// Generated by enhancements/port/game_link_report.py --bridge: the bring-up bridge of pmr_game. Not a fix:',
         '// every name here is still in the link report. Do not edit; re-run the report.',
         'extern "C" [[noreturn]] void pmr_game_trap(const char* name, const char* cls);', '']
    for i, (n, d, cat) in enumerate(traps):
        L.append(f'extern "C" void pmr_bridge_f{i}() __asm__({lit(pre + n)});')
        L.append(f'extern "C" void pmr_bridge_f{i}() {{ pmr_game_trap({lit(d)}, {lit(cat)}); }}')
    for i, (n, t, (ret, tu, td)) in enumerate(wrappers):
        args = ', '.join(f'{c} a{k}' for k, c in enumerate(tu))
        call = ', '.join(f'({c})a{k}' for k, c in enumerate(td))
        L.append(f'// {dm.get(n, n)} -> {ddm.get(t, t)}')
        L.append(f'extern "C" char pmr_bridge_t{i} __asm__({lit(pre + t)});')
        if ret != 'this':
            L.append(f'extern "C" {ret} pmr_bridge_w{i}({args}) __asm__({lit(pre + n)});')
        if ret == 'this':   # a constructor called as a method returning *this
            L.append(f'extern "C" void* pmr_bridge_w{i}({args}) __asm__({lit(pre + n)});')
            L.append(f'extern "C" void* pmr_bridge_w{i}({args}) {{ ((void (*)({", ".join(td)}))'
                     f'(void*)&pmr_bridge_t{i})({call}); return a0; }}')
            continue
        L.append(f'extern "C" {ret} pmr_bridge_w{i}({args}) {{ return (({ret} (*)({", ".join(td)}))'
                 f'(void*)&pmr_bridge_t{i})({call}); }}')
    for i, (n, d, cat) in enumerate(data):
        L.append(f'// {d} ({cat})')
        L.append(f'extern "C" {{ alignas(16) char pmr_bridge_d{i}[256] __asm__({lit(pre + n)}) = {{}}; }}')
    for i, (n, d, cat) in enumerate(vtables):
        L.append(f'extern "C" void pmr_bridge_vt{i}() {{ pmr_game_trap({lit(d + " (a virtual call)")}, {lit(cat)}); }}')
        L.append(f'extern "C" {{ extern void* const pmr_bridge_v{i}[66] __asm__({lit(pre + n)}); }}')
        L.append(f'void* const pmr_bridge_v{i}[66] = {{nullptr, nullptr, ' +
                 ', '.join([f'(void*)&pmr_bridge_vt{i}'] * 64) + '};')
    if COFF:
        # LLD's COFF backend consumes /alternatename directives instead of an ELF linker script.
        for name, target in aliases:
            L.append('__asm__(".section .drectve,\\"yn\\"\\n.ascii \\" /alternatename:' + name + '=' + target + '\\"\\n.text");')
    open(os.path.join(bdir, 'bridge.cpp'), 'w').write('\n'.join(L) + '\n')
    cm = r"""# Generated by game_link_report.py --bridge (see bridge.cpp). Included by game.cmake when PMR_GAME_BRIDGE is ON.
target_sources(pmr_game PRIVATE ${CMAKE_CURRENT_LIST_DIR}/bridge.cpp)
if(APPLE)
  target_link_options(pmr_game PRIVATE "LINKER:-alias_list,${CMAKE_CURRENT_LIST_DIR}/aliases.txt")
elseif(NOT MINGW)
  target_link_options(pmr_game PRIVATE "${CMAKE_CURRENT_LIST_DIR}/aliases.ld")
endif()
if(NOT MINGW)
add_custom_command(TARGET pmr_game PRE_LINK
  COMMAND ${Python3_EXECUTABLE} -I ${PMR_GAME_PORT_DIR}/game_link_report.py --weaken ${CMAKE_CURRENT_LIST_DIR}/weaken.txt ${PMR_OBJCOPY}
  VERBATIM)
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/bridge.cmake)
"""
    # Visible at every configure: a refused alias is a trap that aborts the game when the call is reached.
    nref = sum(refused.values())
    cm += (f'message({"WARNING" if nref else "STATUS"} "pmr_game bridge: {nref} aliases refused, {len(traps)} trap '
           f'functions, {len(vtables)} trap vtables (each aborts the game when reached; '
           f'${{CMAKE_CURRENT_LIST_DIR}}/aliases_refused.tsv, bridge.cpp)")\n')
    open(os.path.join(bdir, 'bridge.cmake'), 'w').write(cm)
    out = [f'bridge ({bdir}): {len(aliases)} aliases with the same registers, {len(wrappers)} converting wrappers '
           f'(narrow / int arguments), {len(traps)} trap functions, '
           f'{len(data)} zeroed data blocks, {len(vtables)} trap vtables, {len(weaken)} duplicate definitions weakened']
    out.append('  aliases refused: ' + (', '.join(f'{v} {k}' for k, v in refused.most_common()) if refused else '0')
               + f' (aliases_refused.tsv; {len(traps)} trap functions in all)')
    return out


def weaken_main(listfile, objcopy):
    by = collections.defaultdict(list)
    for l in open(listfile):
        p = l.rstrip('\n').split('\t')
        if len(p) == 2:
            by[p[0]].append(p[1])
    pre = '_' if DARWIN else ''
    for o, names in by.items():
        if os.path.exists(o):
            subprocess.run([objcopy] + [f'--weaken-symbol={pre}{n}' for n in names] + [o], check=True)


if __name__ == '__main__':
    if len(sys.argv) == 4 and sys.argv[1] == '--weaken':
        weaken_main(sys.argv[2], sys.argv[3])
    else:
        main()
