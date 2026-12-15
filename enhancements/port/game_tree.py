#!/usr/bin/env python3
"""The source tree of the native game binary (target pmr_game in game.cmake).

    python3 -I game_tree.py <decomp> <out> [--ref HEAD] [--no-hooks] [--fixups <file>]

Writes <out>/tree: the decomp's src/ and include/ at <ref> (`git archive`, so uncommitted edits
and untracked files never get in), with the hook patches applied by hooks/hooks.py (`hooks.py apply`, which finds
each hook by function address, so it follows code the decomp moved). The real src/ is never written.
--fixups <file>: bring-up edits applied to the tree last, kept outside the decomp (for a unit that does not compile
natively at this commit yet). One per line: <path> TAB <exact old text> TAB <new text> (\t / \n escapes); a line whose
old text is not found stops the run, so a fixup that the decomp made unnecessary is noticed. tree.txt lists them.
Files whose contents did not change keep their time stamps, so a re-run rebuilds only what changed.

Writes <out>/units.txt (the units pmr_game compiles: every .cpp / .c of tree/src minus game_units_exclude.txt)
and <out>/tree.txt (decomp commit, hook sets, counts) for the link report.
"""
import os, shutil, subprocess, sys, tarfile, io, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ENH = os.path.dirname(HERE)


def sync(src_root, dst_root):
    """Make dst_root's files equal to src_root's; rewrite only files whose bytes differ; drop stale files."""
    keep = set()
    for dp, _, fs in os.walk(src_root):
        for f in fs:
            s = os.path.join(dp, f)
            rel = os.path.relpath(s, src_root)
            keep.add(rel)
            d = os.path.join(dst_root, rel)
            data = open(s, 'rb').read()
            if os.path.exists(d) and open(d, 'rb').read() == data:
                continue
            os.makedirs(os.path.dirname(d), exist_ok=True)
            with open(d, 'wb') as fo:
                fo.write(data)
    for dp, _, fs in os.walk(dst_root):
        for f in fs:
            rel = os.path.relpath(os.path.join(dp, f), dst_root)
            if rel not in keep:
                os.remove(os.path.join(dst_root, rel))


def main():
    args = sys.argv[1:]
    ref, hooks = 'HEAD', True
    if '--ref' in args:
        i = args.index('--ref'); ref = args[i + 1]; del args[i:i + 2]
    mingw = '--mingw' in args
    if mingw:
        args.remove('--mingw')
    fixups = None
    if '--fixups' in args:
        i = args.index('--fixups'); fixups = os.path.abspath(args[i + 1]); del args[i:i + 2]
    if '--no-hooks' in args:
        args.remove('--no-hooks'); hooks = False
    if len(args) != 2:
        sys.exit(__doc__)
    decomp, out = (os.path.abspath(a) for a in args)
    os.makedirs(out, exist_ok=True)
    commit = subprocess.run(['git', '-C', decomp, 'rev-parse', '--short=8', ref], capture_output=True, text=True,
                            check=True).stdout.strip()
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        base = os.path.join(tmp, 'base')
        os.makedirs(base)
        blob = subprocess.run(['git', '-C', decomp, 'archive', '--format=tar', ref, 'src', 'include'],
                              capture_output=True, check=True).stdout
        with tarfile.open(fileobj=io.BytesIO(blob)) as t:
            t.extractall(base, filter='data') if sys.version_info >= (3, 12) else t.extractall(base)
        hook_note = 'none (--no-hooks)'
        if hooks:
            patched = os.path.join(tmp, 'hooked')
            p = subprocess.run([sys.executable, '-I', os.path.join(ENH, 'hooks', 'hooks.py'), 'apply', base, patched],
                               capture_output=True, text=True)
            if p.returncode != 0:
                sys.stderr.write(p.stdout + p.stderr)
                sys.exit('game_tree.py: hooks.py apply failed (the hook anchors do not match this decomp commit)')
            n = 0
            for dp, _, fs in os.walk(patched):
                for f in fs:
                    s = os.path.join(dp, f)
                    d = os.path.join(base, os.path.relpath(s, patched))
                    os.makedirs(os.path.dirname(d), exist_ok=True)
                    shutil.copyfile(s, d); n += 1
            hook_note = f'{n} files patched by hooks.py apply'
        over = []
        if mingw:
            # Use the existing Winsock declarations in the staged game, leaving the matching source intact.
            for name in ('sbinet_formatter.cpp', 'sbinet_library.hh', 'sbinet_lobby.cpp'):
                path = os.path.join(base, 'src', 'lib4ad', name)
                with open(path, 'rb') as f:
                    source = f.read()
                with open(path, 'wb') as f:
                    f.write(source.replace(b'#if defined(_MSC_VER)', b'#if defined(_MSC_VER) || defined(_WIN32)', 1))
        if fixups:
            for k, line in enumerate(open(fixups, encoding='utf-8'), 1):
                if not line.strip() or line.startswith('#'):
                    continue
                p = line.rstrip('\n').split('\t')
                if len(p) != 3:
                    sys.exit(f'game_tree.py: {fixups}:{k}: expected <path> TAB <old> TAB <new>')
                rel, old, new = p[0], *(x.replace('\\t', '\t').replace('\\n', '\n') for x in p[1:])
                f = os.path.join(base, rel)
                text = open(f, encoding='latin-1').read() if os.path.exists(f) else ''
                if old not in text:
                    sys.exit(f'game_tree.py: {fixups}:{k}: the old text is not in {rel} (fixed in the decomp? drop it)')
                open(f, 'w', encoding='latin-1').write(text.replace(old, new, 1))
                over.append(rel)
        sync(base, os.path.join(out, 'tree'))

    excl = {}
    for line in open(os.path.join(HERE, 'game_units_exclude.txt')):
        line = line.split('#', 1)[0].strip()
        if line:
            excl[line] = True
    units = []
    for dp, _, fs in os.walk(os.path.join(out, 'tree', 'src')):
        for f in fs:
            if f.endswith(('.cpp', '.c')):
                units.append(os.path.relpath(os.path.join(dp, f), os.path.join(out, 'tree')))
    units.sort()
    missing = [u for u in excl if u not in units]
    if missing:
        print('game_tree.py: excluded units not in the tree (renamed / moved?): ' + ', '.join(missing))
    kept = [u for u in units if u not in excl]
    new = '\n'.join(kept) + '\n'
    up = os.path.join(out, 'units.txt')
    if not os.path.exists(up) or open(up).read() != new:
        open(up, 'w').write(new)
    with open(os.path.join(out, 'tree.txt'), 'w') as f:
        f.write(f'decomp\t{commit}\nhooks\t{hook_note}\nunits\t{len(units)}\ncompiled\t{len(kept)}\n'
                f'left_out\t{len(units) - len(kept)}\nfixups\t{" ".join(sorted(set(over))) or "none"}\n')
    print(f'game_tree.py: decomp {commit}, {hook_note}, {len(kept)} of {len(units)} units'
          + (f', fixups: {len(over)}' if over else ''))


if __name__ == '__main__':
    main()
