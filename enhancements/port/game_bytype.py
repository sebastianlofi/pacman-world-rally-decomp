#!/usr/bin/env python3
"""The by-value types of the native game's functions: regenerates game_bytype.tsv, which game_link_report.py reads.

    python3 -I game_bytype.py <game_src> [--out game_bytype.tsv] [--llvm <llvm prefix>] [-j 4]

<game_src> is game_tree.py's output directory (tree/ and units.txt; <build>/game_src in a pmr_game build). Every unit
is parsed with clang and the plugin game_bytype_dump.cpp (built here, into a temporary directory: needs clang's
development headers, e.g. Homebrew llvm, found automatically on macOS), which records each enum / class / struct /
union type a function takes or returns by value: its size and how the 64-bit ABIs pass it (see the plugin's header).

Why: the link report's bridge may pass a by-value type as an int (an alias over an int parameter, a converting
wrapper) only when the type really is an integer to the ABI: an enum, or a trivial record of at most 4 bytes that is
all INTEGER. A class with a copy constructor / destructor goes by hidden reference, an 8-byte record fills a 64-bit
register, a record over 16 bytes goes in memory: as an int each arrives as garbage. The demangled names the report
works from do not tell an enum from a class, so it takes the answer from this list, generated from the declarations
the game is compiled from; a type the list does not know is refused (no alias, no wrapper: a trap and a line in
aliases_refused.tsv).

Output columns: type (as c++filt spells it in a demangled function name; a typedef: its name as written, which is
what the report reads from an extern "C" declaration), kind (enum / record / typedef <enum / record / int / float /
pointer>), size, class (enum, int: s / u; record: R = hidden reference, E = empty, M = memory > 16 bytes, else I / S
per eightbyte), declarations
(file:line of each distinct definition). A name defined differently in different units (local views) lists every
variant in kind / size / class joined by '|'; the report treats it as integer-like only if every variant is.
Re-run after decomp exports that add or change by-value types (the report names unknown types it refuses).
"""
import collections
import concurrent.futures
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ENH = os.path.dirname(HERE)


def find_llvm(arg):
    for p in ([arg] if arg else []) + ['/opt/homebrew/opt/llvm', '/usr/local/opt/llvm', '/usr/lib/llvm', '/usr']:
        if p and os.path.exists(os.path.join(p, 'include', 'clang', 'AST', 'ASTConsumer.h')) \
                and os.path.exists(os.path.join(p, 'bin', 'clang++')):
            return p
    sys.exit('game_bytype: no clang with development headers found (--llvm <prefix>: <prefix>/include/clang and '
             '<prefix>/bin/clang++)')


def main():
    args = sys.argv[1:]
    opt = {}
    pos = []
    i = 0
    while i < len(args):
        if args[i] in ('--out', '--llvm', '-j'):
            opt[args[i]] = args[i + 1]
            i += 2
        else:
            pos.append(args[i])
            i += 1
    if len(pos) != 1:
        sys.exit(__doc__)
    gsrc = os.path.abspath(pos[0])
    tree = os.path.join(gsrc, 'tree')
    units = [u.strip() for u in open(os.path.join(gsrc, 'units.txt')) if u.strip()]
    out = opt.get('--out', os.path.join(HERE, 'game_bytype.tsv'))
    llvm = find_llvm(opt.get('--llvm'))
    cxx = os.path.join(llvm, 'bin', 'clang++')
    darwin = sys.platform == 'darwin'
    sdk = []
    if darwin:
        sdk = ['-isysroot', subprocess.run(['xcrun', '--show-sdk-path'], capture_output=True, text=True,
                                           check=True).stdout.strip()]
    tmp = tempfile.mkdtemp(prefix='game_bytype.')
    try:
        plugin = os.path.join(tmp, 'game_bytype.so')
        cmd = [cxx, '-std=c++17', '-shared', '-fPIC', '-fno-rtti', '-O1', '-I' + os.path.join(llvm, 'include'),
               os.path.join(HERE, 'game_bytype_dump.cpp'), '-o', plugin] + sdk
        if darwin:
            cmd += ['-undefined', 'dynamic_lookup']
        subprocess.run(cmd, check=True)
        # the flags of pmr_game_units (game.cmake), parse only
        flags = sdk + ['-std=gnu++17', '-fsyntax-only', '-x', 'c++', '-fms-extensions', '-fno-rtti', '-fno-strict-aliasing',
                       '-fwrapv', '-w', '-DPMR_ENHANCED=1', '-DPMR_ENH_DEVELOPER=1',
                       '-I' + os.path.join(tree, 'include'), '-I' + os.path.join(tree, 'src'), '-I' + ENH,
                       '-fplugin=' + plugin, '-Xclang', '-add-plugin', '-Xclang', 'game_bytype']

        def one(k_u):
            k, u = k_u
            raw = os.path.join(tmp, f'{k}.raw')
            r = subprocess.run([cxx] + flags + ['-Xclang', '-plugin-arg-game_bytype', '-Xclang', 'out=' + raw,
                                                os.path.join(tree, u)], capture_output=True, text=True)
            return u, r.returncode, raw

        failed = []
        lines = []
        with concurrent.futures.ThreadPoolExecutor(int(opt.get('-j', 4))) as ex:
            for u, rc, raw in ex.map(one, enumerate(units)):
                if rc:
                    failed.append(u)
                if os.path.exists(raw):
                    lines += [l.rstrip('\n').split('\t') for l in open(raw, errors='replace') if l.strip()]
        if failed:
            # a unit clang cannot parse would hide its types: stop rather than write a partial list
            sys.exit('game_bytype: clang failed on ' + ', '.join(failed))
        mangled = sorted({l[0] for l in lines if not l[0].startswith('=')})
        dem = subprocess.run(['c++filt'], input='\n'.join(mangled), capture_output=True,
                             text=True, check=True).stdout.split('\n')
        name = {m: d.replace('typeinfo name for ', '', 1) for m, d in zip(mangled, dem)}
        name.update({l[0]: l[0][1:] for l in lines if l[0].startswith('=')})   # typedefs: the name as written
        var = collections.defaultdict(dict)   # name -> {(kind, size, class): {file:line}}
        for m, kind, size, cls, where in lines:
            where = os.path.relpath(where, tree) if where.startswith(tree) else where
            var[name[m]].setdefault((kind, size, cls), set()).add(where)
        with open(out, 'w') as f:
            f.write('# generated by game_bytype.py from game_tree.py\'s tree (' + str(len(units)) + ' units); '
                    'do not edit\n')
            tt = os.path.join(gsrc, 'tree.txt')
            if os.path.exists(tt):
                f.write('# ' + open(tt).readline().strip() + '\n')
            f.write('type\tkind\tsize\tclass\tdeclarations\n')
            for n in sorted(var):
                vs = sorted(var[n])
                f.write('\t'.join([n, '|'.join(v[0] for v in vs),
                                   '|'.join(v[1] for v in vs), '|'.join(v[2] for v in vs),
                                   ' '.join(sorted(set().union(*var[n].values())))[:300]]) + '\n')
        print(f'game_bytype: {len(var)} types from {len(units)} units -> {out}')
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()
