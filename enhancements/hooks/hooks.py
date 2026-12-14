#!/usr/bin/env python3
"""Hook points of the enhanced build, as edits to the decomp sources, and the patch generator.

Usage:
  python3 -I enhancements/hooks/hooks.py check    <decomp-root>             anchors still match?
  python3 -I enhancements/hooks/hooks.py generate <decomp-root> [out-dir]   write 00-includes.patch
                                                                            and NN-<feature>.patch
  python3 -I enhancements/hooks/hooks.py apply    <decomp-root> <dest-root> patched copy of the
                                                                            touched files only
  python3 -I enhancements/hooks/hooks.py table    <decomp-root>             the hook table of
                                                                            hooks/README.md

Every hook wraps the original lines as the `#else` branch of `#ifdef PMR_ENHANCED` (or adds an
enhanced-only block), so the matching build (which never defines PMR_ENHANCED) compiles exactly the
original code.

How hooks are found (robust to the decomp moving and renaming code):
  - A hook names its function by ADDRESS. The file is the one whose `// FUNCTION: PMR 0x...`
    annotation has that address (searched in src/ on every run, so moved functions are followed),
    and anchors are searched only inside that function (annotation .. closing brace).
  - An anchor is an exact line, a tuple of spellings, or R("regex") (full match of the line, so
    renamed globals / members / casts can be allowed for); OPEN / END are the function's own
    braces, start=BODY is everything between them, FN(addr) is the position before the comment
    block above a function's annotation (where new helpers go).
  - Replacement text may be a function of the original lines, so it keeps the decomp's current
    spelling of what it re-uses.
  - `check` also looks up every global / member / address-named function the enhanced code uses
    (g_*, m_*, *_XXXXXX) in the patched file, so a rename that would only break the enhanced
    compile is reported as well.
00-includes.patch adds `#include "game/HookApi.h"` (inside #ifdef PMR_ENHANCED) after the first
#include of every touched file; apply it first, then any of the feature patches, in any
combination. The patches are applied with `git apply` (or `patch -p1`) in the decomp repository;
nothing here writes to it.
"""
import difflib
import os
import re
import sys

# Every inserted block is followed by a `#line` that gives the following original lines their original numbers
# (and a replaced block's #else branch too), so __LINE__ in the matching build is unchanged: the engine's debug
# `new (__FILE__, __LINE__)` puts line numbers into the code (Game.cpp). The numbers are
# recomputed by number_lines() after every edit.
LINE_MARK = "   // ENH-LINE"
LINE_RESTORE = "#line 0" + LINE_MARK + "\n"
# Files that get no `#line`: in Game.cpp the debug new no longer depends on line
# numbers, and cl 13.10 orders some COMDATs (the ??_E thunks of Network_Process_Game / Thing_Base) differently
# after a `#line` directive: with them 1 MSVC object differed, without them 0.
NO_LINE_RESTORE = {"src/PMR/Game.cpp"}


def strip_line_restores(text):
    return "".join(l for l in text.splitlines(keepends=True)
                   if not (l.startswith("#line") and l.rstrip("\r\n").endswith(LINE_MARK)))


INCLUDE = ('#ifdef PMR_ENHANCED   // ENH-HOOK: include (enhancements/game/HookApi.h)\n#include "game/HookApi.h"\n#endif\n'
           + LINE_RESTORE)


def number_lines(text):
    """Rewrites every `#line N   // ENH-LINE` with the original line number of the line after it: original lines
    are those outside the enhanced branch of an ENH-HOOK block (and not ENH-LINE lines themselves)."""
    lines = text.splitlines(keepends=True)
    orig, mode, depth = 1, "orig", 0
    rx_if = re.compile(r"\s*#\s*if(n?def)?\b")
    rx_else = re.compile(r"\s*#\s*else\b")
    rx_endif = re.compile(r"\s*#\s*endif\b")
    for i, l in enumerate(lines):
        if l.rstrip("\r\n").endswith(LINE_MARK) and l.startswith("#line"):
            nl = l[len(l.rstrip("\r\n")):]
            lines[i] = f"#line {orig}{LINE_MARK}{nl}"
            continue
        if mode == "orig":
            if l.startswith("#ifdef PMR_ENHANCED   // ENH-HOOK"):
                mode, depth = "enh", 0
            else:
                orig += 1
        elif mode == "enh":
            if rx_if.match(l):
                depth += 1
            elif rx_endif.match(l):
                if depth:
                    depth -= 1
                else:
                    mode = "orig"
            elif rx_else.match(l) and not depth:
                mode = "origpart"
        else:   # the original code in a replaced block's #else branch
            if rx_if.match(l):
                depth += 1
                orig += 1
            elif rx_endif.match(l):
                if depth:
                    depth -= 1
                    orig += 1
                else:
                    mode = "orig"
            else:
                orig += 1
    return "".join(lines)


class R:
    """A line anchor given as a regular expression (full match of the line without its newline)."""

    def __init__(self, pattern):
        self.rx = re.compile(pattern)

    def __repr__(self):
        return f"R({self.rx.pattern!r})"


class FN:
    """The position before a function's annotation (and the comment block directly above it); with
    several addresses, before the first of them in the file."""

    def __init__(self, *addrs):
        self.addrs = addrs

    def __repr__(self):
        return "FN(" + ", ".join(f"0x{a:08X}" for a in self.addrs) + ")"


class _Sentinel:
    def __init__(self, name):
        self.name = name

    def __repr__(self):
        return self.name


OPEN = _Sentinel("OPEN")   # the function's opening brace line
END = _Sentinel("END")     # the function's closing brace line
BODY = _Sentinel("BODY")   # start=BODY: everything between the braces


class Edit:
    """Replace the lines from `start` to `end` (or `n` lines, or the whole BODY), or add an
    enhanced-only block after `insert_after` / before `insert_before`. `fn` is the function's
    address; 0 = the whole file. `after` moves the search start to a line inside the function.
    `enhanced` is the text, or a function of the original lines."""

    def __init__(self, tag, fn=None, after=None, start=None, end=None, n=None, enhanced="",
                 insert_after=None, insert_before=None, plain=False):
        self.tag, self.fn, self.after, self.start, self.end, self.n = tag, fn, after, start, end, n
        self.enhanced, self.insert_after, self.insert_before, self.plain = enhanced, insert_after, insert_before, plain


class Hook:
    """Edits in one file, found by the first edit's function address; `path` only for files
    without a hooked function (a header)."""

    def __init__(self, function, address, edits, path=None):
        self.function, self.address, self.edits, self.path = function, address, edits, path

    def anchor_fn(self):
        for e in self.edits:
            if e.fn:
                return e.fn
        return None


def _annotation_rx(addr):
    return re.compile(r"// FUNCTION: PMR 0x%08X(?![0-9A-Fa-f])" % addr, re.IGNORECASE)


_FILE_CACHE = {}


def resolve_path(root, hook):
    """The source file that defines the hook's function (its FUNCTION annotation)."""
    if hook.path:
        return hook.path
    addr = hook.anchor_fn()
    key = (os.path.abspath(root), addr)
    if key in _FILE_CACHE:
        return _FILE_CACHE[key]
    rx = _annotation_rx(addr)
    found = []
    for dp, dns, fs in os.walk(os.path.join(root, "src")):
        dns.sort()
        for f in sorted(fs):
            if not f.endswith((".cpp", ".c")):
                continue
            p = os.path.join(dp, f)
            with open(p, newline="", errors="replace") as fh:
                if any(rx.match(line) for line in fh):
                    found.append(os.path.relpath(p, root).replace(os.sep, "/"))
    if len(found) != 1:
        raise SystemExit(f"function 0x{addr:08X} ({hook.function}): defined in {len(found)} files {found}")
    _FILE_CACHE[key] = found[0]
    return found[0]


def _matches(line, anchor):
    s = line.rstrip("\r\n")
    if isinstance(anchor, tuple):
        return any(_matches(line, a) for a in anchor)
    if isinstance(anchor, R):
        return anchor.rx.fullmatch(s) is not None
    return s == anchor


def find_line(lines, anchor, lo, hi, what=""):
    """First line in [lo, hi] matching `anchor`."""
    for i in range(lo, min(hi, len(lines) - 1) + 1):
        if _matches(lines[i], anchor):
            return i
    raise SystemExit(f"anchor not found ({what}): {anchor!r}")


def function_span(lines, addr):
    """(annotation, opening brace, closing brace) line indices of the function at `addr`."""
    rx = _annotation_rx(addr)
    ann = [i for i, l in enumerate(lines) if rx.match(l)]
    if len(ann) != 1:
        raise SystemExit(f"function 0x{addr:08X}: {len(ann)} annotations in the file")
    a = ann[0]
    o = find_line(lines, "{", a + 1, len(lines) - 1, f"opening brace of 0x{addr:08X}")
    c = find_line(lines, "}", o + 1, len(lines) - 1, f"closing brace of 0x{addr:08X}")
    return a, o, c


def before_comment_block(lines, i):
    while i > 0 and lines[i - 1].startswith("//"):
        i -= 1
    return i


def block(tag, enhanced, original):
    return f"#ifdef PMR_ENHANCED   // ENH-HOOK: {tag}\n{enhanced}#else\n{LINE_RESTORE}{original}#endif\n{LINE_RESTORE}"


def _text(enhanced, original):
    return enhanced(original) if callable(enhanced) else enhanced


def apply_edits(text, edits):
    for e in edits:
        lines = text.splitlines(keepends=True)
        if e.fn:
            a, o, c = function_span(lines, e.fn)
            lo, hi = a, c
        else:
            o = c = None
            lo, hi = 0, len(lines) - 1
        base = find_line(lines, e.after, lo, hi, "after") if e.after is not None else lo
        if e.insert_after is not None or e.insert_before is not None:
            anchor = e.insert_after if e.insert_after is not None else e.insert_before
            if anchor is OPEN:
                i = o
            elif anchor is END:
                i = c
            elif isinstance(anchor, FN):
                i = before_comment_block(lines, min(function_span(lines, x)[0] for x in anchor.addrs))
            else:
                i = find_line(lines, anchor, base, hi, "insert")
            pos = i + 1 if e.insert_after is not None else i
            body = _text(e.enhanced, "")
            lines[pos:pos] = [body if e.plain else f"#ifdef PMR_ENHANCED   // ENH-HOOK: {e.tag}\n{body}#endif\n{LINE_RESTORE}"]
        else:
            if e.start is BODY:
                i, j = o + 1, c - 1
            else:
                i = find_line(lines, e.start, base, hi, "start")
                j = i + e.n - 1 if e.n is not None else find_line(lines, e.end, i, hi, "end")
            original = "".join(lines[i:j + 1])
            lines[i:j + 1] = [block(e.tag, _text(e.enhanced, original), original)]
        text = number_lines("".join(lines))
    return text


def with_include(text):
    """The HookApi include block after the file's first #include."""
    lines = text.splitlines(keepends=True)
    for i, l in enumerate(lines):
        if l.startswith("#include"):
            lines.insert(i + 1, INCLUDE)
            return number_lines("".join(lines))
    raise SystemExit("no #include line to put the HookApi include after")


def last_lines(original, k=1):
    return "".join(original.splitlines(keepends=True)[-k:])


# ---------------------------------------------------------------------------------------------
# Features. Functions are named by address; the names in the descriptions are the decomp's current
# ones (PSP names where known) and only feed the patch headers and the README table.
FEATURES = {}

WINMAIN = 0x0047CF20


def _message_loop(original):
    tick = re.search(r"!(\w+)\(\)", original).group(1)   # the game tick (GameTick_4143E0)
    return ("    while (pmr::enh::hooks::PumpEvents())\n"
            f"        if (!{tick}())\n"
            "            break;\n"
            + last_lines(original, 2)                      # the game's and the platform's shutdown
            + "    pmr::enh::hooks::Shutdown();\n")


FEATURES["01-platform-main"] = ("Start directly on SDL3: entry point, start-up checks, save root, message loop, file paths; "
                                "no pack is released while the loading thread still reads it", [
    Hook("WinMain; main (new); OpenFile_475000", "0x0047CF20, 0x00475000", [
        Edit("platform-main, settings-defaults, save-root (enhancements/game/HookApi.h)", fn=WINMAIN,
             start='    void* d3d = LoadLibraryA("D3D8.DLL");', end=R(r"    SetSaveRoot\w*\(path\);"),
             enhanced=lambda o: (
                 "    // SDL3 start-up instead of the D3D8 / 8-bit desktop / sticky-keys checks. Saves stay in the\n"
                 "    // documents folder; Settings.ini is written from enhancements.ini (there is no launcher).\n"
                 "    if (!pmr::enh::hooks::Startup(cmdLine))\n"
                 "        return 0;\n" + last_lines(o).replace("(path)", "(pmr::enh::hooks::SaveRoot())"))),
        Edit("platform-main (no COM)", fn=WINMAIN, start="    CoInitializeEx(0, 0);", n=1, enhanced=""),
        Edit("platform-main (no Bink: the PC data has no movies and nothing reads the handle)", fn=WINMAIN,
             start=R(r'    \w+ = LoadLibraryA\("binkw32\.dll"\);'), n=1,
             enhanced=lambda o: o.replace('LoadLibraryA("binkw32.dll")', "0")),
        Edit("platform-main (message loop)", fn=WINMAIN, start=R(r"    \w+ msg;"), end=R(r"    Shutdown\w*\(\);"),
             enhanced=_message_loop),
        Edit("platform-main (per-platform entry point instead of WinMain)", fn=WINMAIN, insert_after=END,
             enhanced="int main(int argc, char** argv)\n"
                      "{\n"
                      "    return WinMain(0, 0, (char*)pmr::enh::hooks::CommandLine(argc, argv), 1) ? 0 : 1;\n"
                      "}\n"),
        Edit("files, content-path (native separators, case-insensitive lookup; converted packs of installed definitive content "
             "from <user data>/content/packs first: enhancements/common/Paths.h, game/Content.h UsesConvertedPack)", fn=0x00475000,
             insert_before=R(r"    int slot = FindFreeSlot\w*\(\);"),
             enhanced="    char nativeName[260];\n"
                      "    name = pmr::enh::hooks::ResolveFilePath(name, (flags & 1) != 0, nativeName, sizeof(nativeName));\n"),
    ]),
    # Game::Init reads Settings.ini (the button maps among it) from CSIDL_PERSONAL itself, not from the
    # save root: on Windows with a fresh user data folder the enhanced Settings.ini was never read, every button map
    # stayed empty and no key or button reached the game (it worked only while an old Documents copy existed).
    Hook("LoadSettings (Game::Init: Settings.ini)", "0x00413C70", [
        Edit("save-root (Settings.ini from the save root, where the enhanced build writes it)", fn=0x00413C70,
             start=R(r"    SHGetSpecialFolderPathA\(0, path, 5, 1\);.*"), n=1,
             enhanced="    strcpy(path, pmr::enh::hooks::SaveRoot());\n"),
    ]),
    # Closing the window while a pack loaded on the loading thread (the title screen's front-end pack
    # at ~11 s) crashed natively in UnInitialize64: State_TitleScreen::Shutdown releases every loaded pack, and the
    # thread marks its record loaded before it reads the file, so the half-read pack (shader count set, table not
    # yet) was released under it. The original has the same race; LoadDataPack / ReleaseQuadPacks already wait.
    Hook("FileStreaming_Process::ReleaseAllDataPacks", "0x00467B60", [
        Edit("quit-while-loading (the pack being loaded on the loading thread is released only once it is complete)",
             fn=0x00467B60, insert_after=OPEN,
             enhanced="    StallWhileLoadingThreadRunning();\n"),
    ]),
])

FEATURES["02-window-and-resize"] = ("SDL3 window and GL context, window-shaped aspect, live resize", [
    Hook("CreateWindows_47CAB0", "0x0047CAB0", [
        Edit("aspect-0.75 (enhancements/display/DisplayMath.h EngineAspect)", fn=0x0047CAB0,
             start=R(r"    g_openResult = .*->Open\(w, h, 0\.75f, .*\);"), n=1,
             enhanced=lambda o: o.replace("0.75f", "pmr::enh::hooks::WindowAspect(w, h)")),
        Edit("window-create (no FMV helper window: the PC data has no movies)", fn=0x0047CAB0,
             start="    if (g_cfgFullscreen)", end="    }",
             enhanced="    g_fmvHwnd = 0;\n"),
    ]),
    Hook("Display4BF480::Init (Gfx::Display_GL, GL context set-up); Gfx::Display_GL::~Display_GL, _SwapBuffers, SetFocus", "0x004BF480, 0x004BF350, 0x004BF2E0, 0x004BF460", [
        # The whole body, on the real class (agents/w8_gfx_display.h): natively the Display4BF480 view's
        # 32-bit offsets and slots do not hold. BaseInit / Activate are plain calls
        # (Display::Create / ClearBuffer), the views are numbered through EnhSetViewIndex (Viewport.cpp, the class's file).
        Edit("gl-context (enhancements/platform/sdl3/PlatformSDL3.cpp)", fn=0x004BF480, start=BODY,
             enhanced="    // SDL3 window and GL context; window mode from the settings. The GL state set up below is the\n"
                      "    // original's; the drawable's pixel size reaches the engine through display-resize.\n"
                      "    Gfx::Display_GL* enhGl = (Gfx::Display_GL*)(void*)this;\n"
                      "    BaseInit(a, b, c, d);\n"
                      "    bool full = fullscreen != 0;\n"
                      "    if (!Singleton<Gfx::GFX_Base>::pSingleton->m_caps->m_ok)\n"
                      "        return 0;\n"
                      "    enhGl->m_ownsWindow = 0;\n"
                      "    enhGl->m_wnd = pmr::enh::hooks::CreateGameWindow(enhGl->m_size[0], enhGl->m_size[1], enhGl->m_mode, full);\n"
                      "    if (!enhGl->m_wnd)\n"
                      "        return 0;\n"
                      "    *wndOut = enhGl->m_wnd;\n"
                      "    enhGl->m_dc = 0;\n"
                      "    enhGl->m_rc = 0;\n"
                      "    Singleton<Gfx::GFX_Base>::pSingleton->m_caps->m_32bit = enhGl->m_mode == 32;\n"
                      "    glShadeModel(0x1D01);\n"
                      "    glClearColor(0, 0, 0, 0);\n"
                      "    glClearDepth(1.0);\n"
                      "    glEnable(0xB71);\n"
                      "    glDepthFunc(0x203);\n"
                      "    glMatrixMode(0x1700);\n"
                      "    glPixelStorei(0xCF5, 1);\n"
                      "    glHint(0xC50, 0x1102);\n"
                      "    glViewport(0, 0, enhGl->m_width, enhGl->m_height);\n"
                      "    ((Renderer81F168*&)Gfx::GFX_Base::m_pShaderManager)->Reset();\n"
                      "    enhGl->m_74 = (u32)(__w64 unsigned int)enhGl->m_wnd;\n"
                      "    for (u32 i = 0; i < 5; i++) {\n"
                      "        void EnhSetViewIndex(Gfx::Viewport* v, int index);   // Viewport.cpp (before 0x004B9ED0)\n"
                      "        View4C3180* v = new View4C3180;\n"
                      "        EnhSetViewIndex((Gfx::Viewport*)(void*)v, (int)i);\n"
                      "        enhGl->m_views[i] = (Gfx::Viewport*)(void*)v;\n"
                      "    }\n"
                      "    enhGl->SetCurrentViewport((Gfx::ViewIndex)0);\n"
                      "    Activate();\n"
                      "    return enhGl->m_wnd != 0;\n"),
        Edit("gl-context (teardown)", fn=0x004BF350, start=BODY,
             enhanced="    if (m_wnd)\n"
                      "        pmr::enh::hooks::DestroyGameWindow();\n"),
        Edit("gl-context (present: the SDL3 window's swap; the queued prompt glyph images are drawn first)",
             fn=0x004BF2E0, start=R(r"    ::SwapBuffers\(m_dc\);.*"), n=1,
             enhanced="    pmr::enh::hooks::Present();\n"),
        # SetFocus (called by _Resize) made m_dc / m_rc current; both are 0 with the SDL3 context, so
        # the original released the context (wglMakeCurrent(0, 0)) and every later GL call drew nothing.
        Edit("gl-context (focus: the SDL3 context stays current)", fn=0x004BF460, start=BODY,
             enhanced=""),
    ]),
    Hook("EnhSetViewIndex (new, before Gfx::Viewport::Viewport)", "0x004B9ED0", [
        Edit("gl-context (Display_GL::Init numbers its five viewports through the class's own file)", fn=0x004B9ED0,
             insert_before=FN(0x004B9ED0),
             enhanced="void EnhSetViewIndex(Gfx::Viewport* v, int index)\n"
                      "{\n"
                      "    v->m_viewIndex = (Gfx::ViewIndex)index;\n"
                      "}\n\n"),
    ]),
    Hook("EnhApplyDisplayResize (new, after Gfx::Display::Event_EndScene)", "0x004B8A10", [
        Edit("display-resize (enhancements/game/DisplayHooks.h)", fn=0x004B8A10, insert_after=END,
             enhanced="// A coalesced window resize takes the engine's own path, PSP Gfx::Display::Resize (0x004B8940):\n"
                      "// Event_BeginScene applies it (Display_GL::_Resize), Event_EndScene re-fits view 0 and its\n"
                      "// projection.\n"
                      "bool EnhApplyDisplayResize()\n"
                      "{\n"
                      "    int w, h;\n"
                      "    float aspect;\n"
                      "    if (!pmr::enh::hooks::TakeDisplayResize(&w, &h, &aspect))\n"
                      "        return false;\n"
                      "    Gfx::GFX_Base::m_pDisplay->Resize(w, h, aspect, 0);\n"
                      "    return true;\n"
                      "}\n"),
    ]),
    Hook("ViewManager_Process::SetPlayerMode (the screen layout); EnhRelayoutViews (new)", "0x0045C380", [
        Edit("split-screen-views (the view manager, remembered for re-layout on resize)", fn=0x0045C380,
             insert_before=FN(0x0045C380),
             enhanced="static ViewManager_Process* g_enhViewManager = 0;\n"),
        Edit("split-screen-views", fn=0x0045C380, insert_after=OPEN,
             enhanced="    g_enhViewManager = this;\n"),
        Edit("split-screen-views (re-run the layout through PSP ViewManager_Process::ResizeWindow once the display has "
             "its new size, so split views follow)", fn=0x0045C380, insert_after=END,
             enhanced="void EnhRelayoutViews()\n"
                      "{\n"
                      "    static int s_w = -1, s_h = -1;\n"
                      "    if (!g_enhViewManager || !g_enhViewManager->m_playerMode)\n"
                      "        return;\n"
                      "    int w, h;\n"
                      "    GFX()->GetDisplaySize(&w, &h);\n"
                      "    if (w == s_w && h == s_h)\n"
                      "        return;\n"
                      "    s_w = w;\n"
                      "    s_h = h;\n"
                      "    g_enhViewManager->ResizeWindow(w, h);\n"
                      "}\n"),
    ]),
    Hook("Game::Loop", "0x00406DE0", [
        Edit("display-resize, split-screen-views (declarations)", fn=0x00406DE0, insert_before=FN(0x00406DE0),
             enhanced="bool EnhApplyDisplayResize();     // Gfx::Display unit (after 0x004B8A10)\n"
                      "void EnhRelayoutViews();          // ViewManager_Process.cpp (after 0x0045C380)\n"),
        Edit("display-resize (once per frame, before the frame wait)", fn=0x00406DE0, insert_after=OPEN,
             enhanced="    EnhApplyDisplayResize();\n"
                      "    EnhRelayoutViews();\n"),
    ]),
])

FEATURES["03-widescreen-fov"] = ("Hor+ / Vert+ projection per view; the widescreen option no longer forces 16:9 / 4:3; "
                               "the logic keeps the original's 4:3 culling", [
    Hook("Gfx::Viewport::SetProjectionAngle", "0x004B9B80", [
        Edit("view-fov (enhancements/display/DisplayMath.h ComputeProjection)", fn=0x004B9B80,
             start="    float fov = degrees * 0.0087266462f;", end=R(r"    m_lodScale = \(float\)sin\(m_projectionAngle \* 1\.8f\);"),
             enhanced="    // m_projectionAngle keeps the designed 4:3 half-angle; each view gets Hor+ (wide) or Vert+ (tall)\n"
                      "    // from its own size, so neither the aspect correction nor the split views' zoom is needed.\n"
                      "    float fov = degrees * 0.0087266462f;\n"
                      "    if (fov > 0.0f) {\n"
                      "        if (fov == m_projectionAngle && !m_orthoMode && !m_ortho)\n"
                      "            return;\n"
                      "        m_projectionAngle = fov;\n"
                      "    }\n"
                      "    float halfX, sx, sy;\n"
                      "    if (!pmr::enh::hooks::ViewProjection(m_projectionAngle, m_width, m_height, &halfX, &sx, &sy)) {\n"
                      "        halfX = m_projectionAngle;\n"
                      "        sx = 1.0f / (float)tan(m_projectionAngle);\n"
                      "        sy = sx / GFX_Base::m_pDisplay->m_ratio;\n"
                      "    }\n"
                      "    m_projScale.x = sx;\n"
                      "    m_projScale.y = sy;\n"
                      "    m_projScale.z = m_projScale.w = 1.0f;\n"
                      "    m_lodScale = (float)sin(halfX * 1.8f);\n"),
    ]),
    # View-fov keeps m_projectionAngle at the designed 4:3 angle, so everything that still derived the
    # field of view from it saw the 4:3 view on wide screens: the culling frustum (objects and scenery vanished
    # near the left and right edges) and the world-to-2D matrix (coronas, flares). Both now take the projection
    # actually drawn, m_projScale (what Viewport_PC::_SetProjectionMatrix hands gluPerspective).
    Hook("Gfx::Viewport::BuildViewFrustum, BuildWorldToScreenMatrix_, WorldTo2DSpace", "0x004B9740, 0x004B9590, 0x004B90D0", [
        Edit("view-frustum (enhancements/display/DisplayMath.h FrustumHalfAngles: the planes of the projection drawn)",
             fn=0x004B9740, start="    float t = tanf(m_projectionAngle);", end=R(r"    v = atanf\(v\);"),
             enhanced="    float h, v;   // half-angles of the drawn projection (Hor+ / Vert+ per view, view-fov)\n"
                      "    pmr::enh::hooks::FrustumHalfAngles(m_projectionAngle, m_projScale.x, m_projScale.y, &h, &v);\n"),
        Edit("view-frustum (WorldTo2DSpace in the 2D space the HUD draws in: display/DisplayMath.h ScreenProjectionScales)",
             fn=0x004B9590, start=BODY,
             enhanced="    ((Matrix_Base&)m_screen).Clear();\n"
                      "    float rx, ry;\n"
                      "    if (m_ortho) {\n"
                      "        rx = 320.0f;\n"
                      "        ry = 240.0f / GFX_Base::m_pDisplay->m_ratio;\n"
                      "    } else {\n"
                      "        pmr::enh::hooks::ScreenProjectionScales(m_projScale.x, m_projScale.y, m_width, m_height,\n"
                      "                                                m_useScreenSpace ? 0.0f : m_screenScale.x,\n"
                      "                                                m_useScreenSpace ? 0.0f : m_screenScale.y, &rx, &ry);\n"
                      "    }\n"
                      "    m_screen.r0.x = rx;\n"
                      "    m_screen.r2.x = 320.0f;\n"
                      "    m_screen.r2.y = 240.0f;\n"
                      "    m_screen.r2.w = 1.0f;\n"
                      "    m_screen.r1.y = -ry;\n"),
        Edit("view-2d-extent (the projecting view's on-screen 2D rectangle for the screen tests after WorldTo2DSpace: "
             "hooks::Screen2DBounds)", fn=0x004B90D0, insert_after=OPEN,
             enhanced="    pmr::enh::hooks::NoteScreen2DView(m_width, m_height, m_ortho || m_useScreenSpace ? 0.0f : m_screenScale.x,\n"
                      "                                      m_ortho || m_useScreenSpace ? 0.0f : m_screenScale.y);\n"),
    ]),
    # Coronas, flares and attached glows test their WorldTo2DSpace position against [0, 640] x [0, 480]
    # (plus the sprite's half size). On a wide view that is the 4:3 band in the middle: glows in the outer bands
    # were culled. The tests take the projecting view's on-screen rectangle (hooks::Screen2DBounds; the same
    # [0, 640] x [0, 480] at 4:3 and in the original stretch).
    Hook("Coronas_Process::Render", "0x00469D80", [
        Edit("view-2d-extent (hooks::Screen2DBounds)", fn=0x00469D80,
             start=R(r"        if \(scr\.w >= 0\.0f \|\| scr\.x < -half .*"), n=1,
             enhanced=lambda o: _bounds2d(o, "half")),
    ]),
    Hook("Thing_Base::DrawStatelessSlaves (corona slaves)", "0x00439100", [
        Edit("view-2d-extent (hooks::Screen2DBounds)", fn=0x00439100,
             start=R(r"                    if \(scr\.w > 0\.0f && scr\.w < def->m_range->m_far && scr\.x > -k .*"), n=2,
             enhanced=lambda o: _bounds2d(o, "k")),
        Edit("view-2d-extent (hooks::Screen2DBounds)", fn=0x00439100,
             start=R(r"                    if \(scr\.w < 0\.0f \|\| scr\.w > def->m_range->m_far \|\| scr\.x < -k .*"), n=2,
             enhanced=lambda o: _bounds2d(o, "k")),
    ]),
    Hook("Motion::DrawStatelessSlaves (corona slaves)", "0x00448B80", [
        Edit("view-2d-extent (hooks::Screen2DBounds)", fn=0x00448B80,
             start=R(r"            if \(z > 0\.0f && z < def->m_range->m_max && scr\.x > -half .*"), n=1,
             enhanced=lambda o: _bounds2d(o, "half")),
    ]),
    Hook("Thing_Attach::DrawCorona", "0x00482240", [
        Edit("view-2d-extent (hooks::Screen2DBounds)", fn=0x00482240,
             start=R(r"    if \(scr\.w > 0\.0f && scr\.w < farZ && scr\.x > -half .*"), n=2,
             enhanced=lambda o: _bounds2d(o, "half")),
    ]),
    # What the culling lets through is drawn, and drawing writes state the logic reads: a kart's drawn
    # flag (m_a32: near-camera physics, suspension, animation via flag 25), its blink (m_a33 / m_a04), a slave's matrix
    # (SlaveDraw), a wild card's blend. The drawn frustum (view-frustum) is wider than the original's 4:3 one on wide
    # views, so karts in the side bands counted as drawn: the WW / SC / RM intros differed from the original.
    # The gathers that decide what the logic sees take the original's frustum (EnhLogicFrustum: the planes
    # BuildViewFrustum builds with the 4:3 aspect); what only the drawn frustum adds is drawn as draw-only: everything
    # its draw writes into the Things (and their slaves) and the random numbers it takes are given back.
    # Frames between two logic steps (05 game-loop: Off / above 60) draw everything draw-only, so only the logic
    # steps' draws feed the game, as at 60.
    Hook("Gfx::Viewport::FrustumSphereTest, BuildViewFrustum, Viewport; EnhLogicFrustum (new)",
         "0x004B8E80, 0x004B9740, 0x004B9ED0", [
        Edit("logic-frustum (the original's frustum, kept beside the drawn one)", fn=0x004B8E80,
             insert_before=FN(0x004B8E80),
             enhanced="// The original's frustum per view (BuildViewFrustum with the 4:3 aspect, 0.75, as the original culls\n"
                      "// whatever the window's shape), kept beside the drawn one (view-frustum). While EnhLogicFrustum(true),\n"
                      "// FrustumSphereTest answers with it: ThingManager_Process::Render and\n"
                      "// Tiles_Process::RenderQuadrantManagedTile ask it which Things the logic sees drawn.\n"
                      "struct EnhLogicPlanes\n"
                      "{\n"
                      "    const Gfx::Viewport* view;\n"
                      "    Plane planes[6];\n"
                      "};\n"
                      "static EnhLogicPlanes s_enhLogicPlanes[8];\n"
                      "static bool s_enhLogicFrustum;\n"
                      "void EnhLogicFrustum(bool on)\n"
                      "{\n"
                      "    s_enhLogicFrustum = on;\n"
                      "}\n"
                      "static EnhLogicPlanes* EnhLogicPlanesOf(const Gfx::Viewport* v)\n"
                      "{\n"
                      "    for (u32 i = 0; i < 8; i++)\n"
                      "        if (s_enhLogicPlanes[i].view == v)\n"
                      "            return &s_enhLogicPlanes[i];\n"
                      "    return 0;\n"
                      "}\n"
                      "static void EnhBuildLogicFrustum(Gfx::Viewport* v)\n"
                      "{\n"
                      "    EnhLogicPlanes* e = EnhLogicPlanesOf(v);\n"
                      "    if (!e)\n"
                      "        e = EnhLogicPlanesOf(0);\n"
                      "    if (!e)\n"
                      "        return;   // more than 8 views: that one's gathers keep the drawn frustum\n"
                      "    e->view = v;\n"
                      "    Plane* f = e->planes;\n"
                      "    float t = tanf(v->m_projectionAngle);\n"
                      "    float h, w;\n"
                      "    switch (v->m_zoomMode) {\n"
                      "    case 1:\n"
                      "        h = atanf(t / v->m_zoom);\n"
                      "        w = t * 0.75f;\n"
                      "        break;\n"
                      "    case 2:\n"
                      "        h = v->m_projectionAngle;\n"
                      "        w = v->m_zoom * 0.75f * t;\n"
                      "        break;\n"
                      "    default:\n"
                      "        h = v->m_projectionAngle;\n"
                      "        w = t * 0.75f;\n"
                      "        break;\n"
                      "    }\n"
                      "    w = atanf(w);\n"
                      "    float sh = sinf(h);\n"
                      "    float ch = cosf(h);\n"
                      "    float sv = sinf(w);\n"
                      "    float cv = cosf(w);\n"
                      "    Vector n;\n"
                      "    n(0.0f, cv, -sv, 1.0f);\n"
                      "    n.TransformOrientation(v->m_camera);\n"
                      "    f[0].FastCreate(n, v->CameraRow(3));\n"
                      "    n(0.0f, -cv, -sv, 1.0f);\n"
                      "    n.TransformOrientation(v->m_camera);\n"
                      "    f[1].FastCreate(n, v->CameraRow(3));\n"
                      "    n(-ch, 0.0f, -sh, 1.0f);\n"
                      "    n.TransformOrientation(v->m_camera);\n"
                      "    f[2].FastCreate(n, v->CameraRow(3));\n"
                      "    n(ch, 0.0f, -sh, 1.0f);\n"
                      "    n.TransformOrientation(v->m_camera);\n"
                      "    f[3].FastCreate(n, v->CameraRow(3));\n"
                      "    f[4] = v->m_frustum[4];   // near and far: the same planes\n"
                      "    f[5] = v->m_frustum[5];\n"
                      "}\n\n"),
        Edit("logic-frustum (the original's planes while EnhLogicFrustum(true))", fn=0x004B8E80, start=BODY,
             enhanced="    const Plane* f = m_frustum;\n"
                      "    if (s_enhLogicFrustum) {\n"
                      "        EnhLogicPlanes* e = EnhLogicPlanesOf(this);\n"
                      "        if (e)\n"
                      "            f = e->planes;\n"
                      "    }\n"
                      "    int result = 0;\n"
                      "    for (u32 i = 0; i < 6; i++) {\n"
                      "        float d = c.Distance(f[i]);\n"
                      "        if (d > r)\n"
                      "            return -1;\n"
                      "        if (d > -r)\n"
                      "            result = 1;\n"
                      "    }\n"
                      "    return result;\n"),
        Edit("logic-frustum (the original's planes built with the drawn ones)", fn=0x004B9740,
             insert_before="    _BuildViewFrustum();",
             enhanced="    EnhBuildLogicFrustum(this);\n"),
        Edit("logic-frustum (a new view at an old one's address has no original planes yet: the drawn ones, zero, "
             "until its first BuildViewFrustum, as in the original)", fn=0x004B9ED0, insert_after=OPEN,
             enhanced="    if (EnhLogicPlanesOf(this))\n"
                      "        EnhLogicPlanesOf(this)->view = 0;\n"),
    ]),
    Hook("Thing_Base::Draw, SlaveDraw, Release; EnhDrawOnly, EnhKeepThing, EnhGiveBackThing (new)", "0x0043A640, 0x0043B4D0, 0x0043C9D0", [
        Edit("logic-frustum (draw-only: what a draw writes into the Things is given back)", fn=0x0043A640,
             insert_before=FN(0x0043A640),
             enhanced="// Draw-only (logic-frustum): a Thing only the drawn frustum lets through (ThingManager_Process::Render,\n"
                      "// Tiles_Process::RenderQuadrantManagedTile) is drawn without anything the logic could see: every Thing\n"
                      "// drawn meanwhile (the Thing, its slaves, shared slaves) gets its bytes back after its draw, and the random\n"
                      "// numbers are given back when the outermost draw-only scope ends. Only Things of their type's pool are\n"
                      "// kept (a temporary on the stack is not).\n"
                      "void EnhRandomKeep(u32* keep, bool save);   // Random.cpp (after 0x0049D320)\n"
                      "static int s_enhDrawOnly;\n"
                      "static u32 s_enhDrawOnlyRandom[4];\n"
                      "static u8 s_enhKept[0x40000];\n"
                      "static u32 s_enhKeptTop;\n"
                      "void EnhDrawOnly(bool on)\n"
                      "{\n"
                      "    if (on) {\n"
                      "        if (s_enhDrawOnly++ == 0)\n"
                      "            EnhRandomKeep(s_enhDrawOnlyRandom, 1);\n"
                      "    } else if (--s_enhDrawOnly == 0) {\n"
                      "        EnhRandomKeep(s_enhDrawOnlyRandom, 0);\n"
                      "    }\n"
                      "}\n"
                      "u32 EnhKeepThing(Thing_Base* t)\n"
                      "{\n"
                      "    ThingTypeData* d = t->m_pThingTypeData;\n"
                      "    if (!d || !d->m_pThings)\n"
                      "        return 0;\n"
                      "    u32 size = d->m_thingSize;\n"
                      "    u8* p = (u8*)t;\n"
                      "    if (p < d->m_pThings || p >= d->m_pThings + (size_t)size * d->m_thingCount)\n"
                      "        return 0;\n"
                      "    if (s_enhKeptTop + size > sizeof(s_enhKept))\n"
                      "        return 0;\n"
                      "    memcpy(s_enhKept + s_enhKeptTop, p, size);\n"
                      "    s_enhKeptTop += size;\n"
                      "    return size;\n"
                      "}\n"
                      "void EnhGiveBackThing(Thing_Base* t, u32 kept)\n"
                      "{\n"
                      "    if (!kept)\n"
                      "        return;\n"
                      "    s_enhKeptTop -= kept;\n"
                      "    memcpy((void*)t, s_enhKept + s_enhKeptTop, kept);\n"
                      "}\n\n"),
        Edit("logic-frustum (draw-only)", fn=0x0043A640, start=BODY,
             enhanced="    if (s_enhDrawOnly) {\n"
                      "        u32 kept = EnhKeepThing(this);\n"
                      "        char drawn = Draw_Internal();\n"
                      "        EnhGiveBackThing(this, kept);\n"
                      "        return drawn;\n"
                      "    }\n"
                      "    return Draw_Internal();\n"),
        Edit("logic-frustum (draw-only: the slave's matrix and draw)", fn=0x0043B4D0, insert_after=OPEN,
             enhanced="    u32 enhKept = s_enhDrawOnly ? EnhKeepThing(this) : 0;\n"),
        Edit("logic-frustum (draw-only)", fn=0x0043B4D0, insert_before=END,
             enhanced="    EnhGiveBackThing(this, enhKept);\n"),
        Edit("logic-frustum (draw-only: a draw-only draw releases nothing; the original did not draw that Thing, and "
             "its bytes are given back after the draw, so a release (Thing_Tracer::Draw_Internal's spent trail) would "
             "free its sphere-tree entry twice)", fn=0x0043C9D0, insert_after=OPEN,
             enhanced="    if (s_enhDrawOnly)\n"
                      "        return;\n"),
    ]),
    Hook("EnhRandomKeep (new, after RandomAdd)", "0x0049D320", [
        Edit("logic-frustum (draw-only: the random numbers a draw-only scope took are given back)", fn=0x0049D320,
             insert_after=END,
             enhanced="\n"
                      "// Draw-only (logic-frustum, Thing_Base.cpp EnhDrawOnly): save = true keeps the generators' state,\n"
                      "// false puts it back.\n"
                      "void EnhRandomKeep(u32* keep, bool save)\n"
                      "{\n"
                      "    if (save) {\n"
                      "        keep[0] = g_randomNumberGenerator.m_matrixIndex;\n"
                      "        keep[1] = g_randomNumberGenerator.m_3004;\n"
                      "        keep[2] = g_randomNumberGenerator.m_floatIndex;\n"
                      "#if !defined(_MSC_VER)\n"
                      "        keep[3] = s_holdrand;\n"
                      "#endif\n"
                      "    } else {\n"
                      "        g_randomNumberGenerator.m_matrixIndex = keep[0];\n"
                      "        g_randomNumberGenerator.m_3004 = keep[1];\n"
                      "        g_randomNumberGenerator.m_floatIndex = keep[2];\n"
                      "#if !defined(_MSC_VER)\n"
                      "        s_holdrand = keep[3];\n"
                      "#endif\n"
                      "    }\n"
                      "}\n"),
    ]),
    Hook("ThingManager_Process::Render (the original's gather for the logic; the drawn frustum's extra Things "
         "draw-only)", "0x0043F5D0", [
        Edit("logic-frustum (declarations)", fn=0x0043F5D0, insert_before=FN(0x0043F5D0),
             enhanced="void EnhLogicFrustum(bool on);                    // Viewport.cpp (before 0x004B8E80)\n"
                      "void EnhDrawOnly(bool on);                        // Thing_Base.cpp (before 0x0043A640)\n"
                      "u32 EnhKeepThing(Thing_Base* t);\n"
                      "void EnhGiveBackThing(Thing_Base* t, u32 kept);\n"),
        Edit("logic-frustum (the Things the original draws, with the original's frustum)", fn=0x0043F5D0,
             start="        u32 n = m_pDynamicObjectManager->GetObjectsFrustum(mask, entries, 0x400);", n=1,
             enhanced="        EnhLogicFrustum(1);\n"
                      "        u32 n = m_pDynamicObjectManager->GetObjectsFrustum(mask, entries, 0x400);\n"
                      "        EnhLogicFrustum(0);\n"
                      "        if (pmr::enh::hooks::DrawOnlyFrame())\n"
                      "            n = 0;   // a frame between two logic steps (game-loop): every Thing draw-only\n"),
        Edit("logic-frustum (then those only the drawn frustum adds, draw-only)", fn=0x0043F5D0,
             after="            Thing_Base* t = entries[i].m_pThing;", insert_after="        }",
             enhanced="        {\n"
                      "            DOMEntryData enhWide[0x400];\n"
                      "            u32 enhCount = m_pDynamicObjectManager->GetObjectsFrustum(mask, enhWide, 0x400);\n"
                      "            Thing_Base* enhDrawThing = m_pDrawThing;\n"
                      "            for (u32 i = 0; i < enhCount; i++) {\n"
                      "                Thing_Base* t = enhWide[i].m_pThing;\n"
                      "                if (!t || (t->m_thingFlags & 0xD))\n"
                      "                    continue;\n"
                      "                u32 k = 0;\n"
                      "                while (k < n && entries[k].m_pThing != t)\n"
                      "                    k++;\n"
                      "                if (k < n)\n"
                      "                    continue;\n"
                      "                EnhDrawOnly(1);\n"
                      "                u32 kept = EnhKeepThing(t);\n"
                      "                pmr::enh::hooks::InterpThingBegin(t, &t->GetMatrix()->m[0][0]);\n"
                      "                if (t->Draw()) {\n"
                      "                    m_pDrawThing = t;\n"
                      "                    t->DrawSlaves();\n"
                      "                }\n"
                      "                pmr::enh::hooks::InterpThingEnd();\n"
                      "                EnhGiveBackThing(t, kept);\n"
                      "                EnhDrawOnly(0);\n"
                      "            }\n"
                      "            m_pDrawThing = enhDrawThing;\n"
                      "        }\n"),
    ]),
    Hook("Tiles_Process::RenderQuadrantManagedTile, the destructible preview's frustum test", "0x0045BD20", [
        Edit("logic-frustum (declarations)", fn=0x0045BD20, insert_before=FN(0x0045BD20),
             enhanced="void EnhLogicFrustum(bool on);   // Viewport.cpp (before 0x004B8E80)\n"
                      "void EnhDrawOnly(bool on);       // Thing_Base.cpp (before 0x0043A640)\n"),
        Edit("logic-frustum (a preview only the drawn frustum lets through is drawn draw-only: its shared slaves' "
             "draws and the record's w are given back)", fn=0x0045BD20,
             start=R(r"                if \(!\(dist > rad \* rad\) && .*FrustumSphereTestAny\(PMR_LOAD_VEC\(r->m_pos\), r->t13\.m_50\) != -1\) \{"),
             n=1,
             enhanced=lambda o: o
             + "                    EnhLogicFrustum(1);\n"
               "                    bool enhLogic = !pmr::enh::hooks::DrawOnlyFrame()\n"
               "                        && Singleton<Gfx::GFX_Base>::pSingleton->FrustumSphereTestAny(PMR_LOAD_VEC(r->m_pos), r->t13.m_50) != -1;\n"
               "                    EnhLogicFrustum(0);\n"
               "                    float enhW = r->m_pos[3];\n"
               "                    if (!enhLogic)\n"
               "                        EnhDrawOnly(1);\n"),
        Edit("logic-frustum (draw-only ends)", fn=0x0045BD20,
             after=R(r"                        GFX\(\)->DrawShape\(.*"), insert_before="                }",
             enhanced="                    if (!enhLogic) {\n"
                      "                        r->m_pos[3] = enhW;\n"
                      "                        EnhDrawOnly(0);\n"
                      "                    }\n"),
    ]),
    # A kart is drawn only while posed (m_a31): Move_Internal poses it (keyframes, Motion::Update into
    # its bone matrices) only when it was drawn the frame before (m_a32, set by the logic's draw with the original's
    # 4:3 culling). A kart only the drawn frustum lets through (the side bands of a wide view), or one on a frame
    # between two logic steps whose last step did not pose it, was never posed, so Draw_Internal drew nothing: karts
    # vanished near the left and right edges (at 21:9). Such a kart is now posed for its draw the way
    # Move_Internal poses a drawn one, draw-only: its bytes, its bone matrices (GetPerchPosition reads them while
    # m_a31) and the random numbers are given back after the draw, so the logic sees nothing of it.
    Hook("Thing_PMR_Kart::Draw_Internal (a kart the logic did not pose is posed draw-only for its draw)", "0x004292D0", [
        Edit("logic-frustum (kart pose: declarations)", fn=0x004292D0, insert_before=FN(0x004292D0),
             enhanced="u32 EnhKartDrawPose(void* kart);                 // Kart_Update.cpp (after 0x00427AF0)\n"
                      "void EnhKartDrawPoseEnd(void* kart, u32 kept);\n"),
        Edit("logic-frustum (a kart the logic did not pose this frame is posed draw-only for its draw)", fn=0x004292D0,
             start="    if (m_a31 || m_18->m_paused)", n=1,
             enhanced="    u32 enhPose = m_a31 || m_18->m_paused ? 0 : EnhKartDrawPose(this);\n"
                      "    if (m_a31 || m_18->m_paused || enhPose)\n"),
        Edit("logic-frustum (kart pose: given back)", fn=0x004292D0, insert_before="    m_a32 = 1;",
             enhanced="    if (enhPose)\n"
                      "        EnhKartDrawPoseEnd(this, enhPose);\n"),
    ]),
    Hook("EnhKartDrawPose, EnhKartDrawPoseEnd (new, after Thing_PMR_Kart::Move_Internal)", "0x00427AF0", [
        Edit("logic-frustum (kart pose: Move_Internal's pose for a draw, draw-only)", fn=0x00427AF0, insert_after=END,
             enhanced="\n"
                      "// Draw-only pose (logic-frustum, Thing_PMR_Kart::Draw_Internal 0x004292D0): a kart Move_Internal did not\n"
                      "// pose this frame (m_a31 clear) is posed as Move_Internal poses a drawn one. Everything it writes is given\n"
                      "// back by EnhKartDrawPoseEnd after the draw: the kart's bytes (EnhKeepThing), its bone matrices, the random\n"
                      "// numbers (EnhDrawOnly). 0 = not posed (no bones yet, not a pool Thing, already posing).\n"
                      "void EnhDrawOnly(bool on);                         // Thing_Base.cpp (before 0x0043A640)\n"
                      "u32 EnhKeepThing(Thing_Base* t);\n"
                      "void EnhGiveBackThing(Thing_Base* t, u32 kept);\n"
                      "static Matrix s_enhPoseBones[0x100];\n"
                      "static Matrix* s_enhPoseMats;\n"
                      "static u32 s_enhPoseCount;\n"
                      "u32 EnhKartDrawPose(void* kart)\n"
                      "{\n"
                      "    Thing_PMR_Kart* k = (Thing_PMR_Kart*)kart;\n"
                      "    KuBones* bs = k->m_268;\n"
                      "    if (s_enhPoseMats || !bs || !bs->m_mats || !k->m_265)\n"
                      "        return 0;\n"
                      "    EnhDrawOnly(1);\n"
                      "    u32 kept = EnhKeepThing(k);\n"
                      "    if (!kept) {\n"
                      "        EnhDrawOnly(0);\n"
                      "        return 0;\n"
                      "    }\n"
                      "    s_enhPoseMats = bs->m_mats;\n"
                      "    s_enhPoseCount = k->m_265;\n"
                      "    __builtin_memcpy((void*)s_enhPoseBones, (const void*)s_enhPoseMats, sizeof(Matrix) * s_enhPoseCount);\n"
                      "    KuPose pose;\n"
                      "    Vector v0;\n"
                      "    k->Extract_Keyframes(&pose);\n"
                      "    v0.Transform(k->m_140, *k->GetMatrix());\n"
                      "    k->m_250.Update(&v0, &k->m_a0, &pose, 0);\n"
                      "    return kept;\n"
                      "}\n"
                      "void EnhKartDrawPoseEnd(void* kart, u32 kept)\n"
                      "{\n"
                      "    __builtin_memcpy((void*)s_enhPoseMats, (const void*)s_enhPoseBones, sizeof(Matrix) * s_enhPoseCount);\n"
                      "    s_enhPoseMats = 0;\n"
                      "    EnhGiveBackThing((Thing_PMR_Kart*)kart, kept);\n"
                      "    EnhDrawOnly(0);\n"
                      "}\n"),
    ]),
    Hook("GameSettings_Process::SetCodeVariable / GetCodeVariable, case 0x6F", "0x00445AC0, 0x00446240", [
        Edit("widescreen-var (the window's shape decides; the value is kept for the profile)", fn=0x00445AC0,
             after="    case 0x6F:", start=R(r"        if \(m_\w+->m_37 == 1\) \{"),
             end=R(r"        .*->SetView\(0, 0, 0, 0\.75f, 0\);"),
             enhanced=lambda o: (
                 "        if (pmr::enh::hooks::KeepWindowAspect())\n"
                 "            return;\n"
                 + last_lines(o).replace("0.75f", re.search(r"\((m_\w+->m_37) == 1\)", o).group(1) + " == 1 ? 0.5625f : 0.75f"))),
        Edit("widescreen-var (read back the stored value)", fn=0x00446240,
             after="    case 0x6F:", start=R(r"        return .*->(GetAspect|GetDisplayRatio)\(\) == 0\.5625f;"), n=1,
             enhanced="        return m_pProfileData->m_37 == 1;\n"),
    ]),
    Hook("GameSettings_Process::LoadProfile, the profile's widescreen aspect", "0x004455F0", [
        Edit("widescreen-var (a loaded profile does not force 16:9 / 4:3 either)", fn=0x004455F0,
             start=R(r"        if \(m_pProfileData->m_\w+ == 1\)"), n=4,
             enhanced=lambda o: "        if (!pmr::enh::hooks::KeepWindowAspect()) {\n"
                                + "".join("    " + l for l in o.splitlines(keepends=True)) + "        }\n"),
    ]),
])

def _bounds2d(original, half):
    """A screen test of a WorldTo2DSpace result against [0, 640] x [0, 480] widened by `half`, with the projecting
    view's on-screen rectangle instead (hooks::Screen2DBounds: left, top, right, bottom)."""
    o = original
    subs = [("scr.x > -%s" % half, "scr.x > enhB[0] - %s" % half), ("scr.x < -%s" % half, "scr.x < enhB[0] - %s" % half),
            ("scr.y > -%s" % half, "scr.y > enhB[1] - %s" % half), ("scr.y < -%s" % half, "scr.y < enhB[1] - %s" % half),
            ("%s + 640.0f" % half, "%s + enhB[2]" % half), ("%s + 480.0f" % half, "%s + enhB[3]" % half)]
    n = 0
    for a, b in subs:
        n += o.count(a)
        o = o.replace(a, b)
    if n != 4:
        raise SystemExit("view-2d-extent: expected 4 screen bounds in:\n" + original)
    indent = re.match(r"\s*", original).group(0)
    return (indent + "float enhB[4];   // the projecting view's on-screen rectangle (left, top, right, bottom)\n"
            + indent + "pmr::enh::hooks::Screen2DBounds(enhB);\n" + o)


def _switch_operand(original):
    """The stored player mode the original switches on (the view manager's player count; its
    spelling follows the decomp's names)."""
    m = re.search(r"switch \((.+)\)\s*$", original, re.M)
    if not m:
        raise SystemExit("split-screen-hud: no switch on the player mode in GetInterfaceOffsets")
    return m.group(1)


FEATURES["04-split-screen"] = ("Left/right two-player split (enhanced default) with the quarter HUD in each half", [
    Hook("State_Game::InitGame (decomp State_Game_2)", "0x00417CC0", [
        Edit("split-screen-layout (enhancements/game/SplitScreen.h)", fn=0x00417CC0,
             start="    switch (n)", end="    }",
             enhanced="    if (n >= 1 && n <= 4)\n"
                      "        hud->SetPlayerMode(pmr::enh::hooks::SplitLayoutForPlayers(n));\n"),
    ]),
    Hook("Thing_PMR_Kart::GetInterfaceOffsets (decomp Thing_PMR_Kart_26)", "0x004221A0", [
        Edit("split-screen-hud (enhancements/game/SplitScreen.h HudForSlot)", fn=0x004221A0, start=BODY,
             enhanced=lambda o: "    S4221A0_View* v = m_28;\n"
                                "    if (!v) {\n"
                                "        *x = 0;\n"
                                "        *y = 0;\n"
                                "        return 1;\n"
                                "    }\n"
                                f"    return (u32)pmr::enh::hooks::SplitHudForSlot({_switch_operand(o)}, v->m_slot, x, y);\n"),
    ]),
])

FEATURES["05-frame-timing"] = ("Frame wait without busy-waiting, frame cap; Off and caps above 60 draw at the cap, blended between logic steps, while the logic keeps the 60 setting's fixed 17 ms step", [
    Hook("TimeHandler_Throttle (PSP name; the frame wait)", "0x0047D480", [
        Edit("frame-timer (enhancements/game/FrameTiming.h FrameLimiter, LogicClock)", fn=0x0047D480, start=BODY,
             enhanced="    pmr::enh::hooks::WaitFrame(ms);\n"),
    ]),
    Hook("TimeHandler_Init, TimeHandler_Heartbeat (PSP names)", "0x0047D180, 0x0047D1C0", [
        Edit("frame-timer (start the frame clock)", fn=0x0047D180,
             start=R(r"    QueryPerformanceFrequency\(&\w+\);"), end=R(r"    QueryPerformanceCounter\(&\w+\);"),
             enhanced="    pmr::enh::hooks::FrameDeltaMs();\n"),
        Edit("frame-timer (enhancements/game/FrameTiming.h MsAccumulator; the logic clock with the fixed step)", fn=0x0047D1C0,
             start="    __int64 now;", end=R(r"    \w+ = now;"),
             enhanced="    g_iLastDeltaTimeMS = g_iDeltaTimeMS;\n"
                      "    g_iDeltaTimeMS = pmr::enh::hooks::FrameDeltaMs();\n"),
        Edit("frame-timer (no counter frequency to re-read)", fn=0x0047D1C0,
             start=R(r"        QueryPerformanceFrequency\(&\w+\);"), n=1, enhanced=""),
    ]),
    Hook("Game::Loop", "0x00406DE0", [
        Edit("game-loop (declaration)", fn=0x00406DE0, insert_before=FN(0x00406DE0),
             enhanced="bool EnhStateGameDrawOnly(void* state);   // State_Game.cpp (after 0x00419A40)\n"),
        Edit("game-loop (Frame Rate Limit Off / above 60: a frame between two logic steps runs no logic; a race or battle "
             "is drawn again, blended between the last two steps: enhancements/game/FrameTiming.h LogicClock, "
             "game/Interpolation.h)", fn=0x00406DE0,
             insert_after=R(r"    TimeHandler_Throttle\(\w+\);"),
             enhanced=lambda o: "    if (!pmr::enh::hooks::LogicFrame()) {\n"
                                "        if (m_1a4.m_current == &m_2e8c70)\n"
                                "            EnhStateGameDrawOnly(&m_2e8c70);\n"
                                "        return true;\n"
                                "    }\n"),
    ]),
    Hook("State_Game::Heartbeat (its draw); EnhStateGameDrawOnly (new)", "0x00419A40", [
        Edit("interp-state (declaration)", fn=0x00419A40, insert_before=FN(0x00419A40),
             enhanced="void EnhInterpolateCameras(bool draw);   // GFX.cpp (after 0x004B43D0)\n"
                      "void EnhRandomState(bool save);            // Random.cpp (after 0x0049D2F0)\n"
                      "void EnhIntervalState(bool save);          // range4/unit_004B2000.cpp (after 0x004B32D0)\n"
                      "static bool s_enhLogicDrew;   // the last logic step drew the race (EnhStateGameDrawOnly)\n"),
        Edit("game-loop (the logic step drew the race: frames until the next step may draw it again)", fn=0x00419A40,
             insert_after="        m_40 = Singleton<Gfx::GFX_Base>::pSingleton->GetCameraPosition();",
             enhanced="        s_enhLogicDrew = true;\n"),
        Edit("game-loop (the logic step drew nothing (the first step): frames until the next step draw nothing either, "
             "as at 60, where the Things' drawn flags the next step reads stay clear)", fn=0x00419A40,
             insert_after="        m_f9 = 0;",
             enhanced="        s_enhLogicDrew = false;\n"),
        Edit("interp-state (the scene is recorded with the logic's cameras, as at 60; enhancements/game/Interpolation.h)",
             fn=0x00419A40, insert_before="        Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();",
             enhanced="        pmr::enh::hooks::InterpFrameBegin();\n"),
        Edit("interp-state (drawn with the cameras blended between the last two logic steps)", fn=0x00419A40,
             insert_before="        Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();",
             enhanced="        EnhInterpolateCameras(true);\n"),
        Edit("interp-state (the logic's cameras back)", fn=0x00419A40,
             insert_after="        Singleton<Gfx::GFX_Base>::pSingleton->EndScene();",
             enhanced="        EnhInterpolateCameras(false);\n"
                      "        pmr::enh::hooks::InterpFrameEnd();\n"),
        Edit("game-loop (a frame between two logic steps: the race drawn again, no logic)", fn=0x00419A40, insert_after=END,
             enhanced="\n"
                      "// Frame Rate Limit Off / above 60 (enhancements/game/FrameTiming.h LogicClock): a frame between two logic steps\n"
                      "// draws the race again as the draw at the end of Heartbeat does, without any of its logic (no fade step) and\n"
                      "// with a frame time of 0, so the timers the draw itself keeps (radar blips, corona fades) advance only on\n"
                      "// logic frames, as at 60, and with the random numbers and interval records it takes given back. The cameras\n"
                      "// and Things are blended between the last two steps (game/Interpolation.h).\n"
                      "bool EnhStateGameDrawOnly(void* state)\n"
                      "{\n"
                      "    State_Game* s = (State_Game*)state;\n"
                      "    if (!s->m_208 || s->m_f9 || !s_enhLogicDrew)\n"
                      "        return false;\n"
                      "    GameSettings_Process_Game_HB* r = RulesOf((ProcessManager_HB*)s->m_2c);\n"
                      "    const u32 ms = g_iDeltaTimeMS, ms60 = g_iDeltaTime60th;\n"
                      "    const float sec = g_fDeltaTimeSec, fms = g_fDeltaTimeMS, f60 = g_fDeltaTime60th;\n"
                      "    g_iDeltaTimeMS = 0;\n"
                      "    g_iDeltaTime60th = 0;\n"
                      "    g_fDeltaTimeSec = 0.0f;\n"
                      "    g_fDeltaTimeMS = 0.0f;\n"
                      "    g_fDeltaTime60th = 0.0f;\n"
                      "    EnhRandomState(true);\n"
                      "    EnhIntervalState(true);\n"
                      "    pmr::enh::hooks::InterpFrameBegin();\n"
                      "    Singleton<Gfx::GFX_Base>::pSingleton->BeginScene();\n"
                      "    ((ProcessManager_HB*)s->m_2c)->Render(1);\n"
                      "    if (r->IsGamePaused()) {\n"
                      "        Color c;\n"
                      "        *(u32*)&c = 0;\n"
                      "        Singleton<Gfx::GFX_Base>::pSingleton->SetOverlay(c, (Gfx::BlendMode)0, 1);\n"
                      "    } else if (s->m_20e > 0) {\n"
                      "        Color c;\n"
                      "        *(u32*)&c = 0;\n"
                      "        c.a = s->m_20e;\n"
                      "        Singleton<Gfx::GFX_Base>::pSingleton->SetOverlay(c, (Gfx::BlendMode)5, 1);\n"
                      "    }\n"
                      "    EnhInterpolateCameras(true);\n"
                      "    Singleton<Gfx::GFX_Base>::pSingleton->DrawScene();\n"
                      "    Singleton<Gfx::GFX_Base>::pSingleton->EndScene();\n"
                      "    EnhInterpolateCameras(false);\n"
                      "    pmr::enh::hooks::InterpFrameEnd();\n"
                      "    EnhIntervalState(false);\n"
                      "    EnhRandomState(false);\n"
                      "    g_iDeltaTimeMS = ms;\n"
                      "    g_iDeltaTime60th = ms60;\n"
                      "    g_fDeltaTimeSec = sec;\n"
                      "    g_fDeltaTimeMS = fms;\n"
                      "    g_fDeltaTime60th = f60;\n"
                      "    return true;\n"
                      "}\n"),
    ]),
    Hook("EnhRandomState (new, after RandomNumberGenerator_GetRandomFloat)", "0x0049D2F0", [
        Edit("game-loop (what a frame between two logic steps draws takes nothing from the random numbers the logic "
             "draws)", fn=0x0049D2F0, insert_after=END,
             enhanced="\n"
                      "// Frame Rate Limit Off / above 60: the race drawn again between two logic steps (EnhStateGameDrawOnly) gives\n"
                      "// back the random numbers its draw took (sparkles, flicker), so the logic gets the same numbers as at 60.\n"
                      "// save = true keeps the generators' state, false puts it back.\n"
                      "void EnhRandomState(bool save)\n"
                      "{\n"
                      "    static u32 s_floatIndex;\n"
                      "    if (save)\n"
                      "        s_floatIndex = g_randomNumberGenerator.m_floatIndex;\n"
                      "    else\n"
                      "        g_randomNumberGenerator.m_floatIndex = s_floatIndex;\n"
                      "#if !defined(_MSC_VER)\n"
                      "    static unsigned int s_rand;\n"
                      "    if (save)\n"
                      "        s_rand = s_holdrand;\n"
                      "    else\n"
                      "        s_holdrand = s_rand;\n"
                      "#endif\n"
                      "}\n"),
    ]),
    Hook("World_Process::World_Render", "0x0044C560", [
        Edit("game-loop (a frame between two logic steps draws the world but streams nothing: the quadrants were set "
             "and queued by the logic step's own draw, as at 60)", fn=0x0044C560,
             start="        Stream()->Load((WorldGroup**)list.m_data, list.m_count);", n=2,
             enhanced="        if (!pmr::enh::hooks::DrawOnlyFrame()) {\n"
                      "            Stream()->Load((WorldGroup**)list.m_data, list.m_count);\n"
                      "            Stream()->Queue((WorldGroup**)list.m_data, list.m_count, 1, 3);\n"
                      "        }\n"),
    ]),
    Hook("EnhIntervalState (new, after sbi::DistributedInterval's Reset)", "0x004B32D0", [
        Edit("game-loop (what a frame between two logic steps draws leaves the interval scheduler as it was)",
             fn=0x004B32D0, insert_after=END,
             enhanced="\n"
                      "// Frame Rate Limit Off / above 60: drawing the race again between two logic steps (EnhStateGameDrawOnly) must\n"
                      "// not change the interval scheduler the logic uses: World_Render's destructible previews\n"
                      "// (Tiles_Process::RenderQuadrantManagedTile, 0x0045BD20) create a temporary Thing_Destructible whose\n"
                      "// Init_Internal adds an interval record. save = true keeps the scheduler, false puts it back.\n"
                      "void EnhIntervalState(bool save)\n"
                      "{\n"
                      "    static u8 s_copy[sizeof(C4B32D0)];\n"
                      "    void* p = Singleton<sbi::DistributedInterval>::pSingleton;\n"
                      "    if (!p)\n"
                      "        return;\n"
                      "    if (save)\n"
                      "        memcpy(s_copy, p, sizeof(s_copy));\n"
                      "    else\n"
                      "        memcpy(p, s_copy, sizeof(s_copy));\n"
                      "}\n"),
    ]),
    Hook("EnhInterpolateCameras (new, after Gfx::GFX_Base::GetCameraPosition(Gfx::ViewIndex))", "0x004B43D0", [
        Edit("interp-state (each view's camera blended for the draw, the logic's put back after it)", fn=0x004B43D0,
             insert_after=END,
             enhanced="\n"
                      "// The logic's cameras, kept while a frame is drawn with blended ones (enhancements/game/Interpolation.h).\n"
                      "static Matrix s_enhLogicCamera[5];\n"
                      "static bool s_enhCameraBlended[5];\n"
                      "void EnhInterpolateCameras(bool draw)\n"
                      "{\n"
                      "    for (u32 i = 0; i < 5; i++) {\n"
                      "        Gfx::Viewport* v = Gfx::GFX_Base::m_pDisplay->m_views[i];\n"
                      "        if (!draw) {\n"
                      "            if (s_enhCameraBlended[i])\n"
                      "                v->SetCameraMatrix(s_enhLogicCamera[i]);\n"
                      "            s_enhCameraBlended[i] = 0;\n"
                      "            continue;\n"
                      "        }\n"
                      "        float out[16];\n"
                      "        if ((Gfx::GFX_Base::m_pDisplay->m_viewportStates.m_bits & (1 << i)) &&\n"
                      "            pmr::enh::hooks::InterpCamera((int)i, &v->m_camera.m[0][0], out)) {\n"
                      "            s_enhLogicCamera[i] = v->m_camera;\n"
                      "            Matrix m;\n"
                      "            for (int k = 0; k < 16; k++)\n"
                      "                m.m[k / 4][k % 4] = out[k];\n"
                      "            v->SetCameraMatrix(m);\n"
                      "            s_enhCameraBlended[i] = 1;\n"
                      "        }\n"
                      "    }\n"
                      "}\n"),
    ]),
    Hook("ThingManager_Process::Render", "0x0043F5D0", [
        Edit("interp-state (the Thing whose shapes are recorded: enhancements/game/Interpolation.h)", fn=0x0043F5D0,
             start="            if (t && !(t->m_thingFlags & 0xD) && t->Draw())", n=5,
             enhanced="            if (t && !(t->m_thingFlags & 0xD)) {\n"
                      "                pmr::enh::hooks::InterpThingBegin(t, &t->GetMatrix()->m[0][0]);\n"
                      "                if (t->Draw())\n"
                      "                {\n"
                      "                    m_pDrawThing = t;\n"
                      "                    t->DrawSlaves();\n"
                      "                }\n"
                      "                pmr::enh::hooks::InterpThingEnd();\n"
                      "            }\n"),
    ]),
    Hook("Gfx::SceneManager::DrawShape (the four that record a shape state)", "0x004BBE90, 0x004BC000, 0x004BC090, 0x004BC120", [
        Edit("interp-state (the state belongs to the Thing being drawn)", fn=a, insert_after="        State* s = &m_states[m_stateCount++];",
             enhanced="        pmr::enh::hooks::InterpTagState(s);\n")
        for a in (0x004BBE90, 0x004BC000, 0x004BC090, 0x004BC120)
    ]),
    Hook("Gfx::ShaderManager::_DrawSceneSky, _DrawSceneOpaque, _DrawSceneShadows, _DrawSceneAlpha", "0x004C3C70, 0x004C3DC0, 0x004C3E50, 0x004C3ED0", [
        Edit("interp-state (a moving Thing's shape drawn where it is between the last two logic steps)", fn=a,
             start=R(r"( +)SetWorldMatrix\(e->m_state->m_matrix\);"), n=1,
             enhanced=lambda o: o.replace("SetWorldMatrix(e->m_state->m_matrix)",
                                          "SetWorldMatrix((const Matrix*)pmr::enh::hooks::InterpWorldMatrix(e->m_state, e->m_state->m_matrix))"))
        for a in (0x004C3C70, 0x004C3DC0, 0x004C3E50, 0x004C3ED0)
    ]),
    Hook("Gfx::ShaderManager_GL::_Draw_Shadow", "0x004C0D10", [
        Edit("interp-state (the shadow volume follows the blended Thing)", fn=0x004C0D10,
             start="    SetWorldMatrix(((const State*)e.m_state)->m_matrix);", n=7,
             enhanced=lambda o: "    const Matrix* enhWorld = (const Matrix*)pmr::enh::hooks::InterpWorldMatrix(e.m_state, ((const State*)e.m_state)->m_matrix);\n"
                                + o.replace("((const State*)e.m_state)->m_matrix", "enhWorld")),
    ]),
])

FEATURES["06-input"] = ("Keyboard and gamepads through SDL3, hot-plug, rumble", [
    Hook("IO::KeyboardDI::Poll, C4785E0::EnumDevices, IO::JoystickDI::Update, IO::JoystickDI::FFStartConstant / "
         "FFDestroyEffect / FFStartPeriodic / FFStartCondition / FFStopEffect / FFIsPlaying",
         "0x00477570, 0x004786E0, 0x00477870, 0x00477F50, 0x00477E70, 0x004780A0, 0x00478230, 0x00478380, 0x004783B0", [
        Edit("input-devices (keyboard; enhancements/input/EngineInput.h)", fn=0x00477570,
             start=R(r"    if \(\w+\[m_4\]->GetDeviceState\(0x100, m_\w+\) < 0\)"), end="    }",
             enhanced="    pmr::enh::hooks::PollKeyboard((unsigned char*)m_keys);   // the 256-byte key state (+0x10 in the 32-bit layout)\n"),
        # The engine attaches pads to its input sets only here (InputManagerPC::Create_, before the
        # first frame), so attaching just the pads connected then left a controller plugged in later (and every
        # scripted virtual pad) without an engine device: no button reached the game. All four engine pads are
        # attached; PollJoystick routes the player's controller into its slot (neutral while there is none).
        Edit("input-devices (pads by slot: all four attached; hot-plug through PollJoystick's routing)", fn=0x004786E0, start=BODY,
             enhanced="    for (int i = 0; i < 4; i++) {\n"
                      "        m_devices[i].m_17C = true;\n"
                      "        m_devices[i].m_4 = i;\n"
                      "        m_devices[i].m_128 = 2;   // gamepad (DI8DEVTYPE_GAMEPAD)\n"
                      "    }\n"
                      "    return true;\n"),
        Edit("input-devices (pad state; enhancements/input/EngineInput.h FillDIJoyState)", fn=0x00477870,
             start="    if (m_device->Poll() < 0)", end=R(r"    m_device->GetDeviceState\(0x50, &m_state\);"),
             enhanced="    if (!pmr::enh::hooks::PollJoystick(m_4, &m_state))\n"
                      "        return;\n"),
        Edit("force-feedback (enhancements/input/Rumble.h)", fn=0x00477F50, start=BODY,
             enhanced="    pmr::enh::hooks::RumbleConstant(m_4, force, time);\n"
                      "    m_effects[slot].m_time = time;\n"
                      "    return true;\n"),
        # The engine pads have no DirectInput device behind them (m_device 0): every effect call that
        # reached DirectInput crashed (FFCreateEffect at the first race start once a pad was attached). An effect
        # slot is marked in use by bit 31 of its type (m_effect stays 0, so Update's timer never stops a DI effect);
        # rumble goes through RumbleConstant / RumbleStop.
        Edit("force-feedback (effect slots without DirectInput)", fn=0x00477E70, start=BODY,
             enhanced="    m_effects[slot].m_type = 0;\n"
                      "    return true;\n"),
        Edit("force-feedback (periodic: no DirectInput effect)", fn=0x004780A0, start=BODY,
             enhanced="    m_effects[slot].m_time = time;\n"
                      "    return true;\n"),
        Edit("force-feedback (condition: no DirectInput effect)", fn=0x00478230, start=BODY,
             enhanced="    m_effects[slot].m_time = time;\n"
                      "    return true;\n"),
        Edit("force-feedback (stop)", fn=0x00478380, start=BODY,
             enhanced="    pmr::enh::hooks::RumbleStop(m_4);\n"
                      "    return true;\n"),
        Edit("force-feedback (playing)", fn=0x004783B0, start=BODY,
             enhanced="    return false;\n"),
    ]),
    Hook("IO::JoystickDI::FFCreateEffect", "0x00477C40", [
        Edit("force-feedback (a free effect slot, marked by bit 31 of its type; no DirectInput effect)", fn=0x00477C40, start=BODY,
             enhanced="    for (u32 i = 0; i < 15; i++)\n"
                      "        if (!(m_effects[i].m_type & 0x80000000u)) {\n"
                      "            m_effects[i].m_type = 0x80000000u | (u32)type;\n"
                      "            m_effects[i].m_time = 0;\n"
                      "            return i;\n"
                      "        }\n"
                      "    return (u32)-1;\n"),
    ]),
])

FEATURES["07-options-code-variables"] = ("Enhancement settings as code variables 0xE000-0xE0FF for the Options menu", [
    Hook("GameSettings_Process::SetCodeVariable / GetCodeVariable", "0x00445AC0, 0x00446240", [
        Edit("code-variables (enhancements/game/OptionsMenu.h)", fn=0x00445AC0,
             insert_after="        return;",
             enhanced="    if (pmr::enh::hooks::SetCodeVariable(code, index, value))\n"
                      "        return;\n"),
        Edit("code-variables", fn=0x00446240, insert_after=R(r"    if \(m_\w+\) \{"),
             enhanced="    unsigned enhValue;\n"
                      "    if (pmr::enh::hooks::GetCodeVariable(code, index, &enhValue))\n"
                      "        return enhValue;\n"),
    ]),
])

_DRAW2D = (0x004BFF30, 0x004BF8C0, 0x004BFC90, 0x004BF9E0)
_SCALE_Y = R(r"        scale\.y = (?!1\.0f;).*;")   # the view's logical->pixel scale (not screen space's 1.0f)

FEATURES["08-hud-anchoring"] = ("HUD and menus keep their shape: uniform 2D scale, centred 640x480 box, objects anchored to their edges", [
    Hook("Gfx::Viewport::SetSize (the logical scales)", "0x004B9470", [
        Edit("hud-scale (enhancements/game/HudHooks.h)", fn=0x004B9470,
             start="        m_logicalScale.Set(640.0f / (float)m_width, 480.0f / (float)m_height);", n=2,
             enhanced="        float sx, sy;   // one uniform scale for both axes (or the original stretch, HUD Layout setting)\n"
                      "        pmr::enh::hooks::LogicalScale(m_width, m_height, &sx, &sy);\n"
                      "        m_logicalScale.Set(1.0f / sx, 1.0f / sy);\n"
                      "        m_screenScale.Set(sx, sy);\n"),
    ]),
    Hook("EnhLogicalOrigin (new); Gfx::Interface_PC::DrawTriFan, DrawLine, DrawQuadS, DrawBitBlt",
         "0x004BFF30, 0x004BF8C0, 0x004BFC90, 0x004BF9E0", [
        Edit("hud-origin (the view's size: Cam4B9470 m_width / m_height)", fn=_DRAW2D[0], insert_before=FN(*_DRAW2D),
             enhanced="static void EnhLogicalOrigin(float sx, float sy, float* ox, float* oy)\n"
                      "{\n"
                      "    const int* size = (const int*)((const u8*)Gfx::GFX_Base::m_pView + 0x234);\n"
                      "    pmr::enh::hooks::AddLogicalOrigin(size[0], size[1], sx, sy, ox, oy);\n"
                      "}\n"),
    ] + [Edit("hud-origin (enhancements/game/HudHooks.h: the 640x480 box centred in the view)" if a == _DRAW2D[0] else "hud-origin",
              fn=a, insert_after=_SCALE_Y,
              enhanced="        EnhLogicalOrigin(scale.x, scale.y, &origin.x, &origin.y);\n") for a in _DRAW2D]),
    # Text that is not pre-scaled (Print / Print(len): IsLinear and IsScaled clear) is drawn from a
    # screen-unit copy whose primitives carry the screen flag, so the draws above add no logical origin: on screens
    # wider than 4:3 such text sat one origin too far left (the race HUD's "LAP" off screen, "1/3" at the edge).
    Hook("Gfx::Text::Text(const Gfx::Text&) (the screen-unit copy Print draws)", "0x004B66A0", [
        Edit("hud-origin (text: the copy's position gets the centred 640x480 box origin, as the logical 2D draws)",
             fn=0x004B66A0, insert_after=R(r"    m_pos\.Mul\(.*src\.m_pos\);"),
             enhanced="    {\n"
                      "        const u8* view = (const u8*)GFX_Base::m_pView;\n"
                      "        const int* size = (const int*)(view + 0x234);\n"
                      "        const float* s = (const float*)(view + 0x248);\n"
                      "        float ox = 0.0f, oy = 0.0f;\n"
                      "        pmr::enh::hooks::AddLogicalOrigin(size[0], size[1], s[0], s[1], &ox, &oy);\n"
                      "        m_pos.x += ox;\n"
                      "        m_pos.y += oy;\n"
                      "    }\n"),
    ]),
    Hook("EnhHudBegin / EnhHudEnd, EnhRaceMap, EnhRadar*, EnhBlipMapApply, EnhTextScale (new); InterfaceObject::RenderText, InterfaceObject::DrawMapBlip, InterfaceObject::DrawRadar, InterfaceObject::Render", "0x0046D960, 0x004706C0, 0x00473B60, 0x00474780", [
        Edit("hud-draw (text: the anchoring's factor for the text object being drawn)", fn=0x0046D960, insert_before=FN(0x0046D960),
             enhanced="// The anchoring's factor (logical units per design unit, the HUD size) of the text object being\n"
                      "// drawn, set by EnhHudBegin. RenderText draws everything of the text at it: the glyphs (EnhHudBegin: the object's\n"
                      "// text scale), the box the text is aligned in, the shadow / outline offsets and the object's text offset\n"
                      "// (drawing the box and the glyphs at 100 % would make HUD size 75 % text 1 / 0.75 too large and set it low).\n"
                      "// `unscaled`: a text printed 1:1 (Script_Ele_Text m_scaled 0) that EnhHudBegin prints scaled by the factor: the\n"
                      "// scale RenderText is given (an outline pass's glyph scale) does not apply to it, as in the original's 1:1 print.\n"
                      "struct EnhText474780 { const void* obj; float k[2]; bool unscaled; };\n"
                      "static EnhText474780 g_enhText = { 0, { 1.0f, 1.0f }, false };\n"
                      "static float EnhTextScale(const void* o, int axis)\n"
                      "{\n"
                      "    return g_enhText.obj == o ? g_enhText.k[axis] : 1.0f;\n"
                      "}\n"),
        Edit("hud-draw (text: shadow / outline offsets at the anchoring's factor)", fn=0x0046D960, insert_after="    Gfx::Text t(false);",
             enhanced="    float enhK[2] = { EnhTextScale(this, 0), EnhTextScale(this, 1) };\n"
                      "    pos.x *= enhK[0];\n"
                      "    pos.y *= enhK[1];\n"
                      "    if (g_enhText.obj == this && g_enhText.unscaled)\n"
                      "        scale = 1.0f;\n"),
        Edit("hud-draw (text: the object's text offset at the anchoring's factor)", fn=0x0046D960, start="    t.m_48 = m_330;", n=2,
             enhanced="    t.m_48 = m_330 * enhK[0];\n"
                      "    t.m_4C = m_334 * enhK[1];\n"),
        Edit("hud-draw (text: the box the text is aligned in at the anchoring's factor)", fn=0x0046D960, start="        t.m_boxW = box->m_w;", n=2,
             enhanced="        t.m_boxW = box->m_w * enhK[0];\n"
                      "        t.m_boxH = box->m_h * enhK[1];\n"),
        Edit("hud-draw (text: the box the text is placed by at the anchoring's factor)", fn=0x0046D960, start="        size.x = box->m_w;", n=2,
             enhanced="        size.x = box->m_w * enhK[0];\n"
                      "        size.y = box->m_h * enhK[1];\n"),
        Edit("hud-draw, split-screen-menus (object fields: InterfaceObject, InterfaceData)",
             fn=0x00473B60, insert_before=FN(0x00473B60),
             enhanced="// The object's absolute logical position and size this frame (InternRender adds its parent's, +0x238;\n"
                      "// the slot's SetOffset is already in) go through the anchoring rule and are restored after drawing.\n"
                      "// 2D kinds only: sprites, windows, pie slices, radar / map parts, text. 3D parts (an attached Thing,\n"
                      "// geometry, motions) and sub-interfaces (their own objects come through here) are left alone. An emitter (kind 4)\n"
                      "// is not moved: its particles are mapped where its interface is placed (EnhHudBegin -> DrawEmitter).\n"
                      "// `panel`: the radar's panel element, placed for DrawRadar (the blips are drawn at its position).\n"
                      "// Images are classified and moved by their drawn centre: position - size / 2 * pivot (Script_Elements +0x24).\n"
                      "// The fields by name, so the native 64-bit layout (pointer-sized members) is read right; by byte\n"
                      "// offset the native build anchored nothing and wrote the position over a pointer.\n"
                      "// The Options menu's Resolution row is drawn dimmed while windowed (hooks::MenuElementDimmed).\n"
                      "struct EnhHud474780 { float pos[2]; float size[2]; float placed[2]; bool moved; bool dimmed; u32 colour; Script_Ele_Text* glyphs;\n"
                      "                      bool scaledText; EnhText474780 text; bool emitter; };\n"
                      "// The race map image (Script_Elements type 0x25) in split screen. DrawStandardImage adds the course's\n"
                      "// split-screen offset (`drawn`); the map is placed from where the original's HUD style puts it (`authored`: the same,\n"
                      "// except side by side with the quarter HUD), as one map on the whole screen (game/SplitScreen.h RaceMapOffsets,\n"
                      "// game/HudHooks.h ClassifyRaceMap). Anchored as player 1's part without the offset, side by side put it at design\n"
                      "// y 318..574 of 480 (mostly below the window).\n"
                      "static bool EnhRaceMap(const InterfaceObject* p, float drawn[2], float authored[2])\n"
                      "{\n"
                      "    drawn[0] = drawn[1] = authored[0] = authored[1] = 0.0f;\n"
                      "    if (p->m_def->m_type != 0x25 || !Singleton<World_Process>::pSingleton->World_GetWorldData())\n"
                      "        return false;\n"
                      "    const ViewSprite* w = (const ViewSprite*)Singleton<World_Process>::pSingleton->World_GetWorldData();\n"
                      "    return pmr::enh::hooks::RaceMapOffsets((int)((ThingManager*&)Singleton<ThingManager_Process>::pSingleton)->m_rules->m_mode,\n"
                      "                                           w->m_a4, w->m_a8, drawn, authored);\n"
                      "}\n"
                      "// Whether the slot's objects are placed with a player's SetOffset. A player's interfaces (the\n"
                      "// race HUD from Player_Base::RefreshInterface, the kart's, and the sub-interfaces their objects create, which get\n"
                      "// their holder's source) have the player as their source (m_src). The pause menu's backdrop and burst (and other\n"
                      "// screens' sub-interfaces) also carry m_92 with offset 0, 0 but belong to no player: the original draws them on the\n"
                      "// whole screen (adding 0, 0), whoever paused. Taken as a player's offset 0, 0 they matched player 1's split-screen\n"
                      "// cell: the backdrop was drawn in player 1's view (side by side at the window's bottom edge, y 480; top / bottom,\n"
                      "// three and four players at y 341 of 480) instead of at the screen's centre with the pause menu.\n"
                      "static int EnhHasOffset(const InterfaceData* slot)\n"
                      "{\n"
                      "    return slot->m_92 && slot->m_src;\n"
                      "}\n"
                      "static void EnhHudBegin(InterfaceObject* o, const InterfaceData* slot, EnhHud474780* h, bool panel = false)\n"
                      "{\n"
                      "    h->moved = false;\n"
                      "    h->glyphs = 0;\n"
                      "    h->scaledText = false;\n"
                      "    h->emitter = false;\n"
                      "    h->dimmed = !panel && pmr::enh::hooks::MenuElementDimmed(o->m_def);\n"
                      "    if (h->dimmed) {\n"
                      "        h->colour = o->m_colour;\n"
                      "        o->m_color.r = (u8)(o->m_color.r * 2 / 5);\n"
                      "        o->m_color.g = (u8)(o->m_color.g * 2 / 5);\n"
                      "        o->m_color.b = (u8)(o->m_color.b * 2 / 5);\n"
                      "    }\n"
                      "    int kind = o->m_type, type = o->m_21c;\n"
                      "    bool part = type == 7 || type == 0x1E || type == 0x20 || type == 0x26;\n"
                      "    bool sprite = kind == 0 || kind == 1 || kind == 0x11 || kind == 0x12 || kind == 0xD || kind == 0xF;\n"
                      "    // A particle emitter. Its particles live in the original's design units (AddParticle: from\n"
                      "    // the emitter, or along the selected text) and DrawEmitter queues them there; they are mapped to where the\n"
                      "    // emitter's interface is placed (hooks::HudEmitterPoint), so the menus' selection sparkle stays on the\n"
                      "    // selected row of the centred, HUD-sized group. Unmapped, at HUD size 75 % it sat 0.6 rows above it.\n"
                      "    if (!panel && kind == 4 && !o->m_24c) {\n"
                      "        const InterfaceObject* ep = o->m_238;\n"
                      "        h->emitter = pmr::enh::hooks::HudEmitterBegin(o->m_def, ep ? ep->m_def : 0, slot, slot->m_c != 0, EnhHasOffset(slot),\n"
                      "                                                       slot->m_offset.x, slot->m_offset.y,\n"
                      "                                                       o->m_x + (ep ? ep->m_x : 0.0f), o->m_y + (ep ? ep->m_y : 0.0f));\n"
                      "        return;\n"
                      "    }\n"
                      "    if (!panel && (o->m_24c || (!part && !sprite && kind != 5)))\n"
                      "        return;\n"
                      "    bool text = !panel && !part && kind == 5;\n"
                      "    const InterfaceObject* parent = o->m_238;\n"
                      "    float in[4] = { o->m_x, o->m_y, o->m_w, o->m_h };\n"
                      "    if (parent) {\n"
                      "        in[0] += parent->m_x; in[1] += parent->m_y; in[2] += parent->m_w; in[3] += parent->m_h;\n"
                      "    }\n"
                      "    const Script_Elements* def = o->m_def;\n"
                      "    // Boxed text (Script_Ele_Text m_boxed and the object's m_70; RenderText) is placed by its box like an image;\n"
                      "    // other text is a point (its width is not known here). m_w / m_h stay the text scale.\n"
                      "    Script_Ele_Text* box = text && def ? def->m_textDef : 0;\n"
                      "    bool boxed = box && box->m_boxed && o->m_70;\n"
                      "    float r[4] = { in[0], in[1], boxed ? (float)box->m_w : in[2], boxed ? (float)box->m_h : in[3] };\n"
                      "    bool unscaled = text && !boxed && box && !box->m_scaled;   // printed 1:1 whatever m_w holds (it may be 0):\n"
                      "    if (unscaled)                                               // a unit size gives the anchoring's factor\n"
                      "        r[2] = r[3] = 1.0f;\n"
                      "    const float* pivot = (text && !boxed) || !def ? 0 : &def->m_pivotX;\n"
                      "    if (pivot) {\n"
                      "        r[0] -= r[2] * 0.5f * pivot[0];\n"
                      "        r[1] -= r[3] * 0.5f * pivot[1];\n"
                      "    }\n"
                      "    float mapDrawn[2] = { 0.0f, 0.0f }, mapAuthored[2] = { 0.0f, 0.0f };\n"
                      "    bool map = !text && EnhRaceMap(o, mapDrawn, mapAuthored);\n"
                      "    r[0] += mapAuthored[0];\n"
                      "    r[1] += mapAuthored[1];\n"
                      "    float out[4];\n"
                      "    if (!pmr::enh::hooks::HudPlace(def, parent ? parent->m_def : 0, slot, map ? 2 : boxed ? 3 : text, slot->m_c != 0,\n"
                      "                                   EnhHasOffset(slot), slot->m_offset.x, slot->m_offset.y, r, out))\n"
                      "        return;\n"
                      "    float kx = r[2] > 0.0f ? out[2] / r[2] : 1.0f, ky = r[3] > 0.0f ? out[3] / r[3] : 1.0f;\n"
                      "    out[0] -= mapDrawn[0];\n"
                      "    out[1] -= mapDrawn[1];\n"
                      "    if (pivot) {\n"
                      "        out[0] += out[2] * 0.5f * pivot[0];\n"
                      "        out[1] += out[3] * 0.5f * pivot[1];\n"
                      "    }\n"
                      "    if (boxed || unscaled) {    // the placed size is the box's (the unit's): the text scale times the factor\n"
                      "        out[2] = in[2] * kx;\n"
                      "        out[3] = in[3] * ky;\n"
                      "    }\n"
                      "    h->pos[0] = o->m_x; h->pos[1] = o->m_y; h->size[0] = o->m_w; h->size[1] = o->m_h;\n"
                      "    h->moved = true;\n"
                      "    o->m_x = out[0] - (parent ? parent->m_x : 0.0f);\n"
                      "    o->m_y = out[1] - (parent ? parent->m_y : 0.0f);\n"
                      "    o->m_w = out[2] - (parent ? parent->m_w : 0.0f);\n"
                      "    o->m_h = out[3] - (parent ? parent->m_h : 0.0f);\n"
                      "    h->placed[0] = o->m_w; h->placed[1] = o->m_h;\n"
                      "    // Unscaled text (Script_Ele_Text m_scaled 0) prints its glyphs at 1:1 whatever m_w holds, so with\n"
                      "    // a HUD size below 100 % its position shrank toward the anchor but its glyphs did not (\"LAP 1/5\": the digits\n"
                      "    // ran into LAP). For the draw it is printed scaled by the anchoring's factor (RenderText's m_scaled path).\n"
                      "    // Boxed text too, and the rest of the text at the same factor (EnhTextScale). InternRender adds\n"
                      "    // the parent's size to m_w, so the parent's is taken off here as for the position.\n"
                      "    if (text && box && (kx < 0.9999f || kx > 1.0001f || ky < 0.9999f || ky > 1.0001f)) {\n"
                      "        if (!box->m_scaled) {\n"
                      "            h->glyphs = box;\n"
                      "            box->m_scaled = 1;\n"
                      "            o->m_scaleX = kx - (parent ? parent->m_w : 0.0f);\n"
                      "            o->m_scaleY = ky - (parent ? parent->m_h : 0.0f);\n"
                      "        }\n"
                      "        h->scaledText = true;\n"
                      "        h->text = g_enhText;\n"
                      "        g_enhText.obj = o;\n"
                      "        g_enhText.k[0] = kx;\n"
                      "        g_enhText.k[1] = ky;\n"
                      "        g_enhText.unscaled = h->glyphs != 0;\n"
                      "    }\n"
                      "}\n"
                      "static void EnhHudEnd(InterfaceObject* o, const EnhHud474780* h)\n"
                      "{\n"
                      "    if (h->dimmed)\n"
                      "        o->m_colour = h->colour;\n"
                      "    if (h->glyphs)\n"
                      "        h->glyphs->m_scaled = 0;\n"
                      "    if (h->scaledText)\n"
                      "        g_enhText = h->text;\n"
                      "    if (h->emitter)\n"
                      "        pmr::enh::hooks::HudEmitterEnd();\n"
                      "    if (!h->moved)\n"
                      "        return;\n"
                      "    o->m_x = h->pos[0]; o->m_y = h->pos[1]; o->m_w = h->size[0]; o->m_h = h->size[1];\n"
                      "}\n"
                      "// The object InternRender is drawing (set by Render around it): DrawRadar reads the radar object's own\n"
                      "// unanchored size from it.\n"
                      "static const InterfaceObject* g_enhHudObject = 0;\n"
                      "static const EnhHud474780* g_enhHud = 0;\n"
                      "// The blips are computed in the panel's design space (its unanchored top-left and size, the\n"
                      "// radar object's unanchored m_w) and DrawMapBlip maps the quad into the anchored panel (EnhBlipMapApply):\n"
                      "// every term of the blip's place follows the panel, the 320 of a rotated map (Opts m_7e) and the split-screen\n"
                      "// offsets included, and the blip size is scaled once\n"
                      "// (m_w is already anchored by the radar object's own Render). A map image (Script_Elements type 0x25) is drawn\n"
                      "// with the course's split-screen offset added unscaled (DrawStandardImage), so the mapping keeps that offset\n"
                      "// as it is too (the same offset DrawMapBlip adds).\n"
                      "static void EnhRadarOffset(const InterfaceObject* p, float* ox, float* oy)\n"
                      "{\n"
                      "    float drawn[2], authored[2];\n"
                      "    EnhRaceMap(p, drawn, authored);\n"
                      "    *ox = drawn[0];\n"
                      "    *oy = drawn[1];\n"
                      "}\n"
                      "static void EnhRadarCorner(const InterfaceObject* p, float* x, float* y)\n"
                      "{\n"
                      "    *x = p->m_x;\n"
                      "    *y = p->m_y;\n"
                      "    if (p->m_def->m_alignX == 0.0f)\n"
                      "        *x -= p->m_w * 0.5f;\n"
                      "    else if (p->m_def->m_alignX == 1.0f)\n"
                      "        *x -= p->m_w;\n"
                      "    if (p->m_def->m_alignY == 0.0f)\n"
                      "        *y -= p->m_h * 0.5f;\n"
                      "    else if (p->m_def->m_alignY == 1.0f)\n"
                      "        *y -= p->m_h;\n"
                      "}\n"
                      "struct EnhRadar474780 { float x, y; float w; bool on; };\n"
                      "// Before the panel is placed: its design top-left (DrawRadar's own alignment rule).\n"
                      "static void EnhRadarDesign(const InterfaceObject* p, EnhRadar474780* r)\n"
                      "{\n"
                      "    EnhRadarCorner(p, &r->x, &r->y);\n"
                      "    r->on = false;\n"
                      "}\n"
                      "// After it is placed (x, y: its anchored top-left): the blip mapping, and the radar object's m_w unanchored for\n"
                      "// DrawMapBlip. Returns the top-left the blips are computed from.\n"
                      "static void EnhRadarBegin(const InterfaceObject* p, InterfaceObject* radar, const EnhHud474780* ph, float x, float y,\n"
                      "                          EnhRadar474780* r, float* bx, float* by)\n"
                      "{\n"
                      "    *bx = x;\n"
                      "    *by = y;\n"
                      "    if (!ph->moved || ph->size[0] == 0.0f)\n"
                      "        return;\n"
                      "    float ox, oy;\n"
                      "    EnhRadarOffset(p, &ox, &oy);\n"
                      "    g_enhBlipMap.on = true;\n"
                      "    g_enhBlipMap.k = ph->placed[0] / ph->size[0];\n"
                      "    g_enhBlipMap.dx = r->x + ox;\n"
                      "    g_enhBlipMap.dy = r->y + oy;\n"
                      "    g_enhBlipMap.px = x + ox;\n"
                      "    g_enhBlipMap.py = y + oy;\n"
                      "    *bx = r->x;\n"
                      "    *by = r->y;\n"
                      "    r->on = true;\n"
                      "    r->w = radar->m_w;\n"
                      "    if (g_enhHudObject == radar && g_enhHud->moved)\n"
                      "        radar->m_w = g_enhHud->size[0];\n"
                      "}\n"
                      "static void EnhRadarEnd(InterfaceObject* radar, const EnhRadar474780* r)\n"
                      "{\n"
                      "    g_enhBlipMap.on = false;\n"
                      "    if (r->on)\n"
                      "        radar->m_w = r->w;\n"
                      "}\n"),
        Edit("hud-draw (radar: blips mapped into the anchored panel)", fn=0x004706C0, insert_before=FN(0x004706C0),
             enhanced="// Set by DrawRadar (EnhRadarBegin) while it draws the blips: a blip quad computed in the\n"
                      "// radar panel's design space goes to the anchored panel, P' = (px, py) + (P - (dx, dy)) * k.\n"
                      "struct EnhBlipMap474780 { bool on; float dx, dy, px, py, k; };\n"
                      "static EnhBlipMap474780 g_enhBlipMap = { false, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };\n"
                      "template <class V> static void EnhBlipMapApply(V* q)\n"
                      "{\n"
                      "    if (!g_enhBlipMap.on)\n"
                      "        return;\n"
                      "    for (int i = 0; i < 4; i++) {\n"
                      "        q[i].x = g_enhBlipMap.px + (q[i].x - g_enhBlipMap.dx) * g_enhBlipMap.k;\n"
                      "        q[i].y = g_enhBlipMap.py + (q[i].y - g_enhBlipMap.dy) * g_enhBlipMap.k;\n"
                      "    }\n"
                      "}\n"),
        Edit("hud-draw (radar: the blip quad mapped into the anchored panel)", fn=0x004706C0,
             insert_before=R(r"    float u = \(float\)\(cell % 4\);"),
             enhanced="    EnhBlipMapApply(q);\n"),
        Edit("hud-draw (radar: the panel's design top-left, then the panel placed)", fn=0x00473B60,
             insert_before=R(r"    float x = p->m_x;"),
             enhanced="    EnhRadar474780 enhRadar;\n"
                      "    EnhRadarDesign(p, &enhRadar);\n"
                      "    EnhHud474780 enhPanel;\n"
                      "    EnhHudBegin(p, item, &enhPanel, true);\n"),
        Edit("hud-draw (radar: panel restored once its position is read; the blips computed in its design space)", fn=0x00473B60,
             insert_before=R(r"    \(\(Interface473B60\*&\)Singleton<InterfaceManager_Process>::pSingleton\)->Place\(.*"),
             enhanced="    EnhHudEnd(p, &enhPanel);\n"
                      "    float enhBlipX, enhBlipY;\n"
                      "    EnhRadarBegin(p, this, &enhPanel, x, y, &enhRadar, &enhBlipX, &enhBlipY);\n"),
        Edit("hud-draw (radar: blips from the panel's design top-left)", fn=0x00473B60,
             start=R(r"                DrawMapBlip\(item, .*"), n=1,
             enhanced=lambda o: o.replace(", x, y, ", ", enhBlipX, enhBlipY, ")),
        Edit("hud-draw (radar: mapping off, the radar's size back)", fn=0x00473B60, insert_before=END,
             enhanced="    EnhRadarEnd(this, &enhRadar);\n"),
        Edit("hud-draw (enhancements/game/HudHooks.h)", fn=0x00474780, start=R(r"    (Update_473D30|InternRender)\(ctx\);"), n=1,
             enhanced=lambda o: ("    EnhHud474780 hud;\n"
                                 "    EnhHudBegin(this, ctx, &hud);\n"
                                 "    const InterfaceObject* enhOuter = g_enhHudObject;\n"
                                 "    const EnhHud474780* enhOuterHud = g_enhHud;\n"
                                 "    g_enhHudObject = this;\n"
                                 "    g_enhHud = &hud;\n"
                                 + o +
                                 "    g_enhHudObject = enhOuter;\n"
                                 "    g_enhHud = enhOuterHud;\n"
                                 "    EnhHudEnd(this, &hud);\n")),
    ]),
    Hook("InterfaceManager_Process::DrawEmitter", "0x00454A00", [
        Edit("hud-draw (particles: mapped where their emitter's interface is placed)", fn=0x00454A00,
             after="                    q[k].y += r->m_y;", insert_after="            }",
             enhanced="            for (int enhK = 0; enhK < 4; enhK++)\n"
                      "                pmr::enh::hooks::HudEmitterPoint(&q[enhK].x, &q[enhK].y);\n"),
    ]),
])

FEATURES["09-intro-skip"] = ("Any key or button skips logo screens and movies; one press during boot skips every boot screen up to the title (they still play by default)", [
    Hook("EnhOnlyInterface (new); InterfaceManager_Process::MoveInterface", "0x00457D10", [
        Edit("logo-skip (a boot screen runs alone: no other top-level interface; its linked child interfaces are part of it)",
             fn=0x00457D10, insert_before=FN(0x00457D10),
             enhanced="static bool EnhOnlyInterface(const InterfaceManager_Process* m)\n"
                      "{\n"
                      "    int n = 0;\n"
                      "    for (int i = 0; i < 0x46; i++)\n"
                      "        if (m->m_slots[i].m_used && !m->m_slots[i].m_linked)\n"
                      "            n++;\n"
                      "    return n == 1;\n"
                      "}\n"),
        Edit("logo-skip (enhancements/game/IntroSkip.h: a timed screen with nothing to select ends its timer, whose own event then runs this frame; during boot a screen timed by a script timer variable, the copyright notice, jumps that timer to its end)",
             fn=0x00457D10, insert_before=R(r"    if \(s->m_1c != .*\) \{"),
             enhanced="    if (!s->m_c && !s->m_src && EnhOnlyInterface(this)) {\n"
                      "        if (s->m_20 && s->m_1c > 0.0f) {\n"
                      "            if (pmr::enh::hooks::SkipRequested(1, s->m_index))\n"
                      "                s->m_1c = 1.0e-6f;   // runs out below (0 would mean 'no timer': the event never fired, the logo stayed)\n"
                      "        } else if (!s->m_20)\n"
                      "            pmr::enh::hooks::SkipScriptTimer(s->m_interface, s->m_vars, s->m_varCount, s->m_index);\n"
                      "    }\n"),
    ]),
    Hook("State_Movie::Heartbeat", "0x0041C7C0", [
        Edit("movie-skip (any button joins the original's Interface Accept, engine button 0x0E)", fn=0x0041C7C0,
             start=R(r"        bool (?:ready|skip) = .*GetButtonState\(-1, 14\) == 3;"), n=1,
             enhanced=lambda o: o.replace(" == 3;", " == 3 || pmr::enh::hooks::SkipRequested(3, (unsigned)(size_t)this);")),
    ]),
    Hook("State_TitleScreen::Initialize", "0x0041E560", [
        Edit("title-start (the title screen starts: boot is over, the boot latch of enhancements/game/IntroSkip.h ends)",
             fn=0x0041E560, insert_after=OPEN,
             enhanced="    pmr::enh::hooks::TitleScreenStarted();\n"),
    ]),
])

FEATURES["10-options-overlay"] = ("Enhancement pages in the Options menu: a registered page is created in place of the original", [
    Hook("InterfaceManager_Process::CreateInterface", "0x004577E0", [
        Edit("interface-overlay (enhancements/game/OptionsOverlay.h)", fn=0x004577E0,
             insert_before=R(r"            \w+\* s = 0;"),
             enhanced="            sc = (C459EB0_Script*)pmr::enh::hooks::OverlayInterface(sc);\n"),
    ]),
    Hook("DataPack_Base::ReleaseDataPack", "0x004A3880", [
        Edit("interface-overlay (enhancements/game/OptionsOverlay.h: a 32-bit build's released pack block ends the overlays "
             "of its pages; the 64-bit loader drops them itself, port/DataPackLoad64.cpp)", fn=0x004A3880,
             insert_after="    UnInitialize(p);",
             enhanced="#if !defined(__LP64__) && !defined(_WIN64)\n"
                      "    pmr::enh::hooks::InterfacePackReleased((const void*)p->m_base, p->m_dataSize);\n"
                      "#endif\n"),
    ]),
])

FEATURES["11-cpu-roster"] = ("Every unlocked character can race as a CPU opponent (random free AI kart per slot; locked ones stay out)", [
    Hook("State_ProgressionManager::LoadWorldProcess, state 7 (the CPU karts)", "0x0041C9F0", [
        Edit("cpu-roster (enhancements/game/CpuRoster.h: each slot draws a random free AI kart instead of the first in pack order; "
             "humans' karts and locked characters stay excluded, the original fallback stays)", fn=0x0041C9F0,
             start="                        for (u32 a = 0; a < m; a++) {", end="                        }",
             enhanced="                        pmr::enh::hooks::PickCpuKarts(ids, n, flags, m, &humans[0x10],\n"
                      "                                                      (unsigned)RandomNumberGenerator_GetRandomInteger(0, 0x7FFF));\n"),
    ]),
])

FEATURES["12-psp-characters"] = ("Mappy and Mr. Driller can be unlocked as on the PSP (no forced lock; gold in all five cups on Normal / Hard); "
                                  "the definitive unlock rules run against the installed content after every gold", [
    Hook("GameSettings_Process_Game::SetCodeVariable_Internal, case 0x82E", "0x004108C0", [
        Edit("character-lock (definitive content: karts 14 / 16 are not forced locked; the PSP build stores the value as is)",
             fn=0x004108C0, after="    case 0x82E:", start="        if (p1 == 16 || p1 == 14)", n=2,
             enhanced="        if ((p1 == 16 || p1 == 14) && !pmr::enh::hooks::DefinitiveContent())\n"
                      "            value = 1;\n"),
    ]),
    Hook("GameSettings_Process_Game::GetMEMCARD_CHARACTER_LOCKED_MODE", "0x0040E6D0", [
        Edit("character-lock (the PC getter writes 1 into karts 14 / 16 on every read, so an unlock never lasts; definitive "
             "content returns the stored value)",
             fn=0x0040E6D0, start="    if (character == 16 || character == 14)", n=2,
             enhanced="    if ((character == 16 || character == 14) && !pmr::enh::hooks::DefinitiveContent())\n"
                      "        v[character] = 1;\n"),
    ]),
    Hook("GameSettings_Process_Game::GetCV_1P_CHAR_SELECTION_WHEEL_CHARACTER_LOCKED", "0x0040E700", [
        Edit("wheel-slots (definitive content: the 1P wheel's slots 16 / 17 are Mr. Driller / Mappy, karts 14 / 16, "
             "game/CharacterWheel.h; the PC's 15 slots have no case for them)",
             fn=0x0040E700, start="    default: return false;", n=1,
             enhanced="    case 16: if (!pmr::enh::hooks::DefinitiveContent()) return false; i = 14; break;\n"
                      "    case 17: if (!pmr::enh::hooks::DefinitiveContent()) return false; i = 16; break;\n"
                      "    default: return false;\n"),
    ]),
    Hook("EnhKartPackLoad / EnhKartPackScript / EnhKartPackRelease (new); static DataPack_PTR::Init", "0x004678B0", [
        Edit("wheel-models (the file streaming's kart pack access for the 1P wheel's models of slots 16 / 17, "
             "game/CharacterSelect.h: Kart pack entries in group 0, the race karts' group, loaded synchronously)",
             fn=0x004678B0, insert_before=FN(0x004678B0),
             enhanced="static char g_enhKartPack[] = \"Kart\";\n"
                      "static int EnhKartPackLoad(unsigned kart)\n"
                      "{\n"
                      "    FileStreaming_Process* fs = DataPack_PTR::m_pFileStreamingProcess;\n"
                      "    int record = fs ? fs->LoadDataPack(g_enhKartPack, 0, kart, 0, 1) : -1;\n"
                      "    if (record >= 0 && !fs->InitializeDataPack(record, 0, 1)) {\n"
                      "        fs->ReleaseDataPack(record, 0, 0);\n"
                      "        record = -1;\n"
                      "    }\n"
                      "    return record;\n"
                      "}\n"
                      "static void* EnhKartPackScript(int record, unsigned kart)\n"
                      "{\n"
                      "    FileStreaming_Process* fs = DataPack_PTR::m_pFileStreamingProcess;\n"
                      "    DataPack* pack = fs && record >= 0 ? fs->GetDataPack(record, 0) : 0;\n"
                      "    return pack ? fs->GetScript(pack, kart) : 0;\n"
                      "}\n"
                      "static void EnhKartPackRelease(int record)\n"
                      "{\n"
                      "    if (DataPack_PTR::m_pFileStreamingProcess && record >= 0)\n"
                      "        DataPack_PTR::m_pFileStreamingProcess->ReleaseDataPack(record, 0, 0);\n"
                      "}\n"),
        Edit("wheel-models (hands the kart pack access to game/CharacterSelect.h)",
             fn=0x004678B0, insert_after="    m_pFileStreamingProcess = p;",
             enhanced="    if (p)\n"
                      "        pmr::enh::hooks::SetKartPacks(&EnhKartPackLoad, &EnhKartPackScript, &EnhKartPackRelease);\n"
                      "    else\n"
                      "        pmr::enh::hooks::SetKartPacks(0, 0, 0);\n"),
    ]),
    Hook("InterfaceManager_Process::ReleaseInterface", "0x00456E90", [
        Edit("wheel-models (a released slot's page, after its objects and their model motions are released: the 1P wheel "
             "releases its Kart pack entries, game/CharacterSelect.h)",
             fn=0x00456E90, insert_after="            ReleaseInterfaceObjects(m_slots[slot].m_parts);",
             enhanced="            pmr::enh::hooks::InterfaceReleased(s->m_script);\n"),
    ]),
    Hook("State_Game::Heartbeat, cup-gold character unlocks", "0x00419A40", [
        Edit("psp-unlocks, content-unlocks (game/Unlocks.h against the installed content: Normal / Hard golds unlock Mappy / "
             "Mr. Driller (PSP 0x00018B1C-0x00018DC4), Subterranean Speedway and the letter hunt / clockbuster / time trial chains; "
             "never locks again; the PC's Pooka / Fygar / Nightmare rules stay as they are)", fn=0x00419A40,
             insert_after="                        r->SetCodeVariable(0x82E, 13, 2, 0, 0, 0);",
             enhanced="                    struct EnhCodeVariables {\n"
                      "                        static unsigned Get(void* s, unsigned code, unsigned index, unsigned difficulty)\n"
                      "                        { return ((GameSettings_Process_Game*)s)->GetCodeVariable(code, index, 0, difficulty, 0); }\n"
                      "                        static void Set(void* s, unsigned code, unsigned index, unsigned value)\n"
                      "                        { ((GameSettings_Process_Game*)s)->SetCodeVariable(code, index, value, 0, 0, 0); }\n"
                      "                    };\n"
                      "                    pmr::enh::hooks::ApplyContentUnlocks(&EnhCodeVariables::Get, &EnhCodeVariables::Set, r);\n"),
    ]),
])

FEATURES["13-audio"] = ("FMOD 3 replaced by our mixer on the platform's audio stream (no fmod.dll)", [
    Hook("the fmod.dll import declarations (used by the Win32 audio units, 0x004AD916..0x004AE455)", "0x004F3660..0x004F36DE", [
        Edit("audio-backend (enhancements/audio/Fsound.h)", fn=0,
             start="struct FSOUND_SAMPLE;", end="}",
             enhanced='#include "audio/Fsound.h"   // the same 22 FSOUND functions, on enhancements/audio (no fmod.dll)\n'),
    ], path="src/BSLibs/Audio/Win32/fmod.h"),
])


FEATURES["14-four-players"] = ("Four local players: one keyboard and one controller map per player, the keyboard in every input set, "
                               "no built-in defaults; three players get a race overview in the fourth quarter", [
    Hook("GameSettings_Process::ButtonMapSection_", "0x0046AB90", [
        Edit("four-players (input/EngineInput.h ButtonMapGroupForSection: [ButtonMap Keyboard1-4] -> groups 0-3, "
             "[ButtonMap Joystick1-4] -> groups 4-7; anything else keeps the original's handling)", fn=0x0046AB90, insert_after=OPEN,
             enhanced="    int enhGroup = pmr::enh::hooks::ButtonMapGroup(name);\n"
                      "    if (enhGroup >= 0 && enhGroup < 8) {\n"
                      "        GameSettings_Process* enhIn = Singleton<GameSettings_Process>::pSingleton;\n"
                      "        enhIn->m_buttonMaps[enhGroup].m_inputSet = enhGroup < 4 ? 0 : 2;   // keyboard / joystick map\n"
                      "        enhIn->m_currentButtonMap = enhGroup;\n"
                      "        return;\n"
                      "    }\n"),
    ]),
    Hook("EnhReloadButtonMaps (new, after GameSettings_Process::ButtonMapPair)", "0x004459C0", [
        Edit("four-players (rebinding acts at once: Game::Loop calls this when game/SplitScreen.cpp TakeButtonMapReload "
             "sees changed bindings; every engine map is read again as Game::Init's INI reader reads Settings.ini, then "
             "every attached device gets its map again)", fn=0x004459C0, insert_after=END,
             enhanced="\nvoid EnhReattachButtonMaps();   // Win32/GameSettings_Process_Game_.cpp (before 0x00413AF0)\n"
                      "void EnhReloadButtonMaps()\n"
                      "{\n"
                      "    GameSettings_Process* gs = Singleton<GameSettings_Process>::pSingleton;\n"
                      "    if (!gs)\n"
                      "        return;\n"
                      "    int saved = gs->m_currentButtonMap;\n"
                      "    const char* section;\n"
                      "    const char* key;\n"
                      "    const char* value;\n"
                      "    for (int i = 0; pmr::enh::hooks::ButtonMapLine(i, &section, &key, &value); i++) {\n"
                      "        if (key) {\n"
                      "            GameSettings_Process::ButtonMapPair(key, value);\n"
                      "            continue;\n"
                      "        }\n"
                      "        gs->m_currentButtonMap = -1;\n"
                      "        GameSettings_Process::ButtonMapSection_(section);\n"
                      "        if (gs->m_currentButtonMap >= 0 && gs->m_currentButtonMap < 8)\n"
                      "            gs->m_buttonMaps[gs->m_currentButtonMap].m_count = 0;   // the section's map is read anew\n"
                      "    }\n"
                      "    gs->m_currentButtonMap = saved;\n"
                      "    EnhReattachButtonMaps();\n"
                      "}\n"),
    ]),
    Hook("EnhReattachButtonMaps (new); GameSettings_Process_Game::DeviceAttached", "0x00413AF0", [
        Edit("four-players (rebinding: DeviceAttached again for every device it has seen; IO::InputSet::SetButtonMap "
             "rebuilds the set's button table from the reloaded map)", fn=0x00413AF0, insert_before=FN(0x00413AF0),
             enhanced="static u32 s_enhAttached[8];   // per input set: the devices DeviceAttached has seen (bit = device)\n"
                      "void EnhReattachButtonMaps()\n"
                      "{\n"
                      "    GameSettings_Process_Game* g = static_cast<GameSettings_Process_Game*>(Singleton<GameSettings_Process>::pSingleton);\n"
                      "    for (u32 set = 0; g && set < 8; set++)\n"
                      "        for (u32 device = 0; device < 32; device++)\n"
                      "            if ((s_enhAttached[set] >> device) & 1)\n"
                      "                g->DeviceAttached((IO::InputSetID)set, device);\n"
                      "}\n\n"),
        Edit("four-players (input/EngineInput.h ButtonMapForDevice: the player's own keyboard / controller map instead of "
             "sets 0-1 only and maps by pad model; the axis table choice stays)", fn=0x00413AF0, start=BODY,
             enhanced="    if ((u32)set < 8 && device < 32)\n"
                      "        s_enhAttached[set] |= 1u << device;\n"
                      "    IO::InputManager* im = Singleton<IO::InputManager>::pSingleton;\n"
                      "    int type = im->GetDeviceType(set, device);\n"
                      "    int map = pmr::enh::hooks::ButtonMapForDevice(set, type, type == 2 ? im->GetDeviceName(set, device) : 0);\n"
                      "    if (map >= 0 && map < 8)\n"
                      "        im->SetButtonMap(set, device, &m_buttonMaps[map]);\n"
                      "    if (type == 2) {\n"
                      "        if (im->GetNumAxes(set, device) == 3)\n"
                      "            im->SetAxisTable(set, device, m_axisTable3, 0x100);\n"
                      "        else\n"
                      "            im->SetAxisTable(set, device, m_axisTable, 0x100);\n"
                      "    }\n"),
    ]),
    Hook("IO::InputManagerPC::Create_ (PSP IO::InputManagerPSP::Create_)", "0x00476660", [
        Edit("four-players (the keyboard in input sets 0 .. KeyboardInputSets() - 1: players 1-4 may share it)", fn=0x00476660,
             start="    int r = m_sets[0].Attach(&m_keyboard);", end="        m_attached(1, r);",
             enhanced="    int r = 0;\n"
                      "    for (u32 enhSet = 0; enhSet < m_numSets && (int)enhSet < pmr::enh::hooks::KeyboardInputSets(); enhSet++) {\n"
                      "        r = m_sets[enhSet].Attach(&m_keyboard);\n"
                      "        if (m_attached)\n"
                      "            m_attached(enhSet, r);\n"
                      "    }\n"),
    ]),
    Hook("GameSettings_Process::CreateButtonMaps", "0x00444CF0", [
        Edit("four-players (no built-in defaults: the enhanced maps in Settings.ini are complete, unbound stays unbound)",
             fn=0x00444CF0, insert_after=OPEN,
             enhanced="    if (!pmr::enh::hooks::UseBuiltInButtonMaps()) {\n"
                      "        for (int enhGroup = 0; enhGroup < 8; enhGroup++)\n"
                      "            m_buttonMaps[enhGroup].m_inputSet = enhGroup < 4 ? 0 : 2;   // keyboards 1-4, joysticks 1-4\n"
                      "        return;\n"
                      "    }\n"),
    ]),
    Hook("Game::Loop", "0x00406DE0", [
        Edit("four-players (rebinding: the engine's button maps follow changed bindings within a quarter second)",
             fn=0x00406DE0, insert_before="    return r;",
             enhanced="    {\n"
                      "        void EnhReloadButtonMaps();   // Win32/GameSettings_Process_Game_.cpp (before 0x00413AF0)\n"
                      "        if (pmr::enh::hooks::TakeButtonMapReload())\n"
                      "            EnhReloadButtonMaps();\n"
                      "    }\n"),
    ]),
    Hook("GameSettings_Process::GetCodeVariable, case 0xD3", "0x00446240", [
        Edit("four-players (number_of_controllers: the local players with an input device, game/SplitScreen.h "
             "LeadingPlayersWithDevices; the original's ConnectedSeqInputSets reads 4 once the keyboard is in every set)",
             fn=0x00446240, start="        return Singleton<IO::InputManager>::pSingleton->CountConnected();", n=1,
             enhanced="        return pmr::enh::hooks::LocalPlayersWithDevices();\n"),
    ]),
    Hook("InterfaceManager_Process::ValueCheck (decomp TestCond)", "0x00456230", [
        Edit("four-players (the main menu's Race takes the consoles' number-of-players path while two or more players "
             "have a device: its build-type variable reads 1 instead of 2 (Gold))", fn=0x00456230,
             insert_after="    int b = t->m_b;",
             enhanced="    pmr::enh::hooks::InterfaceMultiplayerScope enhMultiplayer(s->m_script, s->m_vars);\n"),
    ]),
    Hook("ViewManager_Process::Heartbeat", "0x0045CAF0", [
        Edit("four-players (developer builds: the view probe's input view)", fn=0x0045CAF0, insert_before=FN(0x0045CAF0),
             enhanced="#if PMR_ENH_DEVELOPER\n"
                      "#include \"pmr/KartLayout.h\"   // PMR_KART: Thing_Base's native offsets\n"
                      "namespace IO { class InputManager { public: int GetButtonState(int set, int button) const; }; }   // 0x00475DD0\n"
                      "#endif\n"),
        Edit("four-players (developer builds: the view probe, PMR_ENH_VIEW_LOG; per view its rectangle, the camera's "
             "player, input set, kart velocity and Accelerate state)", fn=0x0045CAF0,
             insert_before="        Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport(saved);",
             enhanced="#if PMR_ENH_DEVELOPER\n"
                      "        {   // Player_Base / Thing_Base offsets (include/pmr/Player.h; pmr/ViewSize.h PMR_PLAYER_*, pmr/KartLayout.h)\n"
                      "            int enhViews[5 * 12];   // kViewProbeValues ints per view (enhancements/game/SplitScreen.h)\n"
                      "            for (int v = 0; v < 5; v++) {\n"
                      "                int* o = enhViews + v * 12;\n"
                      "                for (int k = 0; k < 12; k++)\n"
                      "                    o[k] = -1;\n"
                      "                o[0] = Singleton<Gfx::GFX_Base>::pSingleton->IsViewportEnabled((Gfx::ViewIndex)v) ? 1 : 0;\n"
                      "                Singleton<Gfx::GFX_Base>::pSingleton->SetCurrentViewport((Gfx::ViewIndex)v);\n"
                      "                Singleton<Gfx::GFX_Base>::pSingleton->GetViewportSize(&o[1], &o[2], &o[3], &o[4]);\n"
                      "                const u8* pl = (const u8*)m_viewStack[v]->GetPlayer();\n"
                      "                if (!pl)\n"
                      "                    continue;\n"
                      "                o[5] = *(const int*)(pl + PMR_PLAYER_NUM);   // player number\n"
                      "                o[6] = *(const int*)(pl + PMR_PLAYER_REMOTE - 4);   // input set (the u32 before the remote flag)\n"
                      "                const u8* t = *(const u8* const*)(pl + PMR_PLAYER_THING);   // the kart Thing\n"
                      "                o[7] = t ? 1 : 0;\n"
                      "                for (int c = 0; t && c < 3; c++)\n"
                      "                    o[8 + c] = (int)(((const float*)(t + PMR_KART(0xB0)))[c] * 100.0f);   // Thing_Base velocity\n"
                      "                if ((u32)o[6] < 4)   // the input set's Accelerate (game button 0)\n"
                      "                    o[11] = Singleton<IO::InputManager>::pSingleton->GetButtonState(o[6], 0);\n"
                      "            }\n"
                      "            pmr::enh::hooks::ProbeViews((int)m_playerMode, (int)m_numCameras, enhViews, 5);\n"
                      "        }\n"
                      "#endif\n"),
    ]),
    Hook("ViewManager_Process::SetPlayerMode, case 4 (three players)", "0x0045C380", [
        Edit("four-players (overview: view 4 in the free bottom-right quarter; game/SplitScreen.h)", fn=0x0045C380,
             after="        case 4:", start=R(r"            .*(EnableView|SetViewportState)\((\(Gfx::ViewIndex\))?4, 0\);"), n=1,
             enhanced=lambda o: ("            if (pmr::enh::hooks::SplitOverviewView(4))\n"
                                 "                SetViewDimensions((Gfx::ViewIndex)4, hw, hh, hw, hh, (Gfx::ViewScale)0);\n"
                                 "            else\n    " + o)),
    ]),
    Hook("ViewManager_Process::CreateCamera", "0x0045C230", [
        Edit("four-players (overview: its camera is no sound listener)",
             fn=0x0045C230, start=R(r"            m_soundManager->SetTotalListeners\(m_numCameras\);"), n=1,
             enhanced="            m_soundManager->SetTotalListeners(view == 4 && m_playerMode == 4 ? m_numCameras - 1 : m_numCameras);\n"),
    ]),
    Hook("PMRKartCamera::GetInactiveObject (the kart camera pool)", "0x0042C3F0", [
        Edit("four-players (overview: a fifth kart camera; the pool holds one per view, the overview is a fifth "
             "view in a three-player race and each switch takes a camera before the stack releases the old one)",
             fn=0, start=R(r"    static PMRKartCamera saPool\[4\];.*"), n=1,
             enhanced="    static PMRKartCamera saPool[5];   // 0x0080ACC0 (the original's 4 + the overview's switch)\n"),
        Edit("four-players (overview: the pool's definition, five cameras)", fn=0,
             start="PMRKartCamera PMRKartCamera::saPool[4];", n=1,
             enhanced="PMRKartCamera PMRKartCamera::saPool[5];\n"),
        Edit("four-players (overview: GetInactiveObject searches the five)", fn=0x0042C3F0,
             start="    for (u32 i = 0; i < 4; i++) {", n=1,
             enhanced="    for (u32 i = 0; i < 5; i++) {\n"),
    ]),
    Hook("State_Game::InitGame (decomp State_Game_2)", "0x00417CC0", [
        Edit("four-players (overview: the fourth camera stack, on a kart nobody drives)", fn=0x00417CC0,
             insert_before=R(r"    rules->SetPlayerControls\(\);"),
             enhanced="    if (n == 3 && pmr::enh::hooks::SplitOverviewView(4)) {\n"
                      "        C417CC0_Kart* ov = 0;   // State_Game::Heartbeat re-targets it every frame\n"
                      "        for (C417CC0_Kart* k = list->m_2c; k; k = k->m_1c)\n"
                      "            if (k->IsActive() && (k->m_60 || !ov)) {\n"
                      "                ov = k;\n"
                      "                if (k->m_60)\n"
                      "                    break;\n"
                      "            }\n"
                      "        if (ov) {\n"
                      "            hud->CreateCamera(4, ov, 0, 1.0f);\n"
                      "            hud->EnableView(4, 1);   // as the four-player branch above: SetPlayerMode only sizes it\n"
                      "        }\n"
                      "    }\n"),
    ]),
    Hook("EnhOverviewFollow (new); State_Game::Heartbeat", "0x00419A40", [
        Edit("four-players (overview camera: the kart game/SplitScreen.h OverviewDirector picks, switched like the attract "
             "mode's camera, PushAndReplace)", fn=0x00419A40, insert_before=FN(0x00419A40),
             enhanced="template <class Rules>   // the game-rules view the function's own `r` has\n"
                      "static void EnhOverviewFollow(C419A40_Players* pl, Rules* r)\n"
                      "{\n"
                      "    static unsigned s_ms = 0;\n"
                      "    s_ms += g_iDeltaTimeMS;\n"
                      "    int positions[16];\n"
                      "    unsigned char human[16];\n"
                      "    C419A40_Kart* karts[16];\n"
                      "    int n = 0, humans = 0;\n"
                      "    for (C419A40_Kart* q = pl->m_2c; q && n < 16; q = q->m_1c) {   // every kart, the CPU karts too\n"
                      "        karts[n] = q;\n"
                      "        positions[n] = (int)r->GetCodeVariable(0x7DA, q->GetId(), 0, 0, 0);   // race position\n"
                      "        human[n] = q->IsLocal() ? 1 : 0;   // slot 5, IsHumanPlayer (slot 4, the view's IsActive, is GetPlayerHuman: null for a CPU kart)\n"
                      "        humans += human[n];\n"
                      "        n++;\n"
                      "    }\n"
                      "    if (humans != 3)\n"
                      "        return;\n"
                      "    CameraStack* cam = pl->m_20->m_c4->GetCameraByIndex(3);   // created fourth, after players 1-3\n"
                      "    int pick = pmr::enh::hooks::OverviewKartFor(positions, human, n, s_ms);\n"
                      "    if (!cam || pick < 1 || pick > n || cam->GetNumCameras() == 0)\n"
                      "        return;\n"
                      "    C419A40_Kart* k = karts[pick - 1];\n"
                      "    C419A40_View* top = cam->m_views[cam->GetNumCameras() - 1];\n"
                      "    if (!top || !top->Target() || top->Target() == k || !k->m_44)\n"
                      "        return;   // a scripted (TAC) camera on top, the course intro too: wait for the kart camera, as the attract mode does\n"
                      "    C419A40_Fx* fx = k->m_44->Fx();   // a free kart camera (PMRKartCamera::GetInactiveObject, 5 with the overview)\n"
                      "    if (!fx)\n"
                      "        return;   // none free: keep the current target\n"
                      "    if (!top->Target()->IsLocal())\n"
                      "        top->Target()->m_48 &= ~1;\n"
                      "    fx->Reset();\n"
                      "    fx->Attach(k);\n"
                      "    cam->PushAndReplace(fx, 1);\n"
                      "    k->m_48 |= 1;\n"
                      "}\n"),
        Edit("four-players (overview camera, once per frame)", fn=0x00419A40,
             insert_after=R(r"    GameSettings_Process_Game\w*\* r = RulesOf\(.*m_2c\)?\);"),
             enhanced="    if (pmr::enh::hooks::SplitOverviewView(4))\n"
                      "        EnhOverviewFollow(Players(), r);\n"),
    ]),
])

FEATURES["15-glyph-resolve"] = ("Button prompts follow the player's device: '{' / '}' become the bound button's generated glyph image or its label "
                                 "(in the prompt fonts only: the text fonts' '{' is the registered mark)", [
    Hook("Gfx::Text::Print_", "0x004B6C30", [
        Edit("glyph-resolve (game/PromptArt.h: labels as text; placeholders with an image keep their cell)", fn=0x004B6C30,
             insert_after=OPEN,
             enhanced="    const bool enhPromptFont = pmr::enh::hooks::PromptFont(m_font);   // '{' is a plain mark in the text fonts\n"
                      "    if (enhPromptFont)\n"
                      "        text = pmr::enh::hooks::ResolvePromptText(text, wide, m_angle == 0.0f);\n"
                      "    int enhArt[16];\n"
                      "    u16 enhArtChar[16];\n"
                      "    int enhArtCount = 0;\n"),
        Edit("glyph-resolve (note the placeholder's quad)", fn=0x004B6C30,
             after=R(r"\s+if \(!\(\*GFX_Base::m_pInterface << s\)\)"), insert_before=R(r"\s+all\.m_count\+\+;"),
             enhanced="                    if (enhPromptFont && enhArtCount < 16 && pmr::enh::hooks::PromptGlyphArt(c)) {\n"
                      "                        enhArt[enhArtCount] = all.m_count;\n"
                      "                        enhArtChar[enhArtCount++] = c;\n"
                      "                    }\n"),
        Edit("glyph-resolve (after the alignment: the image goes into the cell, the font's own art is not drawn)", fn=0x004B6C30,
             insert_before=R(r"    return all\.m_size;"),
             enhanced="    for (int enhI = 0; enhI < enhArtCount; enhI++) {\n"
                      "        Flat::VertexF* v = all.m_first + enhArt[enhI] * 2;   // two corners per character (Flat::SpriteA)\n"
                      "        const u8* view = (const u8*)GFX_Base::m_pView;\n"
                      "        float cell[4] = { v[0].m_pos.x, v[0].m_pos.y, v[1].m_pos.x, v[1].m_pos.y };\n"
                      "        v[1].m_pos = v[0].m_pos;\n"
                      "        if (!(m_color.v & 0x00FFFFFF))\n"
                      "            continue;   // a black pass (the drop shadow, an empty glow pass) gets no image: one per placeholder\n"
                      "        pmr::enh::hooks::QueuePromptGlyph(enhArtChar[enhI], cell, *(const float*)(view + 0x248),\n"
                      "                                          *(const float*)(view + 0x24C), (float)*(const int*)(view + 0x228),\n"
                      "                                          (float)*(const int*)(view + 0x224), *(const int*)(view + 0x234),\n"
                      "                                          *(const int*)(view + 0x238));\n"
                      "    }\n"),
    ]),
    Hook("Gfx::Text::PrintBlt_ (bitmap fonts)", "0x004B6760", [
        Edit("glyph-resolve (labels as text: bitmap fonts draw no images)", fn=0x004B6760, insert_after=OPEN,
             enhanced="    if (pmr::enh::hooks::PromptFont(m_font))\n"
                      "        text = pmr::enh::hooks::ResolvePromptText(text, wide, false);\n"),
    ]),
    Hook("Gfx::Text::GetPrintSize_", "0x004B6A20", [
        Edit("glyph-resolve (measured as printed: images only in unrotated glyph-quad text, angle +0x18)", fn=0x004B6A20,
             insert_after=OPEN,
             enhanced="    if (pmr::enh::hooks::PromptFont(m_font))\n"
                      "        text = pmr::enh::hooks::ResolvePromptText(text, wide, !(m_flags & 1) && *(const float*)((const u8*)this + 0x18) == 0.0f);\n"),
    ]),
    # The style table PromptFont reads is filled by FontLayout (set 19's FontManager::Add hook). A slot that is freed,
    # cleared or taken by a pack-header font forgets its style, so a reused slot never keeps an old Add font's style.
    Hook("Gfx::FontManager::Remove", "0x004BE3E0", [
        Edit("glyph-resolve (a freed font slot forgets its FontManager::Add style)", fn=0x004BE3E0,
             insert_after="        memset(s, 0, 8);",
             enhanced="        pmr::enh::hooks::FontSlotCleared(font);\n"),
    ]),
    Hook("Gfx::FontManager::Add (pack-header font)", "0x004BE380", [
        Edit("glyph-resolve (a slot taken by a pack-header font has no FontManager::Add style)", fn=0x004BE380,
             insert_after="    m_fonts[found].m_owned = 0;",
             enhanced="    pmr::enh::hooks::FontSlotCleared((unsigned)found);\n"),
    ]),
    Hook("Gfx::FontManager::Reset", "0x004BE010", [
        Edit("glyph-resolve (slots 1-15 forget their FontManager::Add styles)", fn=0x004BE010, insert_before=END,
             enhanced="    for (unsigned enhSlot = 1; enhSlot < 16; enhSlot++)\n"
                      "        pmr::enh::hooks::FontSlotCleared(enhSlot);\n"),
    ]),
])


FEATURES["16-movie-player"] = ("The intro movie plays where the PSP plays it (State_Movie through FMVideo); not installed = nothing shown, no message", [
    Hook("FMVideo::InitMovie, FMVideo::Heartbeat (the PC's empty movie player)", "0x0041C930, 0x0041C940", [
        Edit("movie-player (movie/MoviePlayer.h EnhancedFMVideo: the converted movie from <user data>/content/movie; "
             "a missing one succeeds and reports finished, like the original)", fn=0x0041C930, start=BODY,
             enhanced="    return pmr::enh::hooks::MovieInit(name, aspect, (int)scale, flags);\n"),
        Edit("movie-player (0 idle, 1 playing, 2 paused, 3 finished)", fn=0x0041C940, start=BODY,
             enhanced="    return pmr::enh::hooks::MovieHeartbeat();\n"),
    ]),
    Hook("State_Movie::Heartbeat, the ReleaseMovie call", "0x0041C7C0", [
        Edit("movie-player (FMVideo::ReleaseMovie, vtable slot 2, is an empty function the PC shares: stop the movie at its call, "
             "after it ended or was skipped)", fn=0x0041C7C0,
             insert_after=R(r"\s+.*Singleton<FMVideo>::pSingleton\)?->(Poll|ReleaseMovie)\(\);"),
             enhanced="        pmr::enh::hooks::MovieRelease();\n"),
    ]),
])


FEATURES["17-definitive-content"] = ("Definitive content: the unlock rules run when a profile loads, so content added later unlocks at once", [
    Hook("GameSettings_Process::LoadProfile", "0x004455F0", [
        Edit("content-unlocks (game/Unlocks.h: state-based, only locked -> just unlocked)", fn=0x004455F0,
             insert_after=R(r"        PostLoadGameData\(\);"),
             enhanced="        if (game && m_state.m_loaded) {\n"
                      "            struct EnhCodeVariables {\n"
                      "                static unsigned Get(void* s, unsigned code, unsigned index, unsigned difficulty)\n"
                      "                { return ((GameSettings_Process*)s)->GetCodeVariable(code, index, 0, difficulty, 0); }\n"
                      "                static void Set(void* s, unsigned code, unsigned index, unsigned value)\n"
                      "                { ((GameSettings_Process*)s)->SetCodeVariable(code, index, value, 0, 0, 0); }\n"
                      "            };\n"
                      "            pmr::enh::hooks::ApplyContentUnlocks(&EnhCodeVariables::Get, &EnhCodeVariables::Set, this);\n"
                      "        }\n"),
    ]),
])

FEATURES["18-platform-branch"] = ("The menu entries of the PSP content (Challenges, Letter Hunt, Clockbuster, arenas 3-4, the 16th level, "
                                  "the four-race Classic Cup, Mappy / Mr. Driller) from the interface's own PSP branch, element by element", [
    Hook("InterfaceManager_Process::CheckConditions", "0x00455CE0", [
        Edit("platform-branch (game/PlatformBranch.h: the page's platform variable reads 4 while an element of an installed PSP "
             "feature is evaluated, 0 otherwise; entries whose content is missing stay hidden)", fn=0x00455CE0,
             after="    if (!p || !p->m_228)", insert_after="        return;",
             enhanced="    // The slot's Script_Interface (InterfaceData::m_interface, pmr/InterfaceManager_Process.h: +0x70 on the PC,\n"
                      "    // +0x90 natively).\n"
                      "    const void* enhScript = s->m_interface;\n"
                      "    if (pmr::enh::hooks::InterfaceElementHidden(p->m_def)) {\n"
                      "        if (!p->m_on) {\n"
                      "            p->m_on = 1;\n"
                      "            p->Reset();\n"
                      "            p->m_changed = 1;\n"
                      "        }\n"
                      "        return;\n"
                      "    }\n"
                      "    pmr::enh::hooks::InterfacePlatformScope enhPlatform(enhScript, p->m_def, s->m_vars);\n"),
    ]),
    Hook("InterfaceManager_Process::ValueCheck (decomp TestCond)", "0x00456230", [
        Edit("platform-branch (the rules of the cup pages follow the PSP layout when its content is installed)", fn=0x00456230,
             insert_after=OPEN,
             enhanced="    pmr::enh::hooks::InterfacePlatformScope enhPlatform(s->m_script, 0, s->m_vars);\n"),
    ]),
    Hook("InterfaceObject::Initialize", "0x00471200", [
        Edit("platform-branch (a text element without text of its own drops the text a reused object kept: the "
             "Clockbuster level page's list text is measured by its cursor emitter before the list sets it, and the "
             "old text lies in the front end's unloaded interface pack)", fn=0x00471200,
             insert_before="        SetText((const char**)d->m_4);",
             enhanced="        if (!d->m_4) {\n"
                      "            m_label.m_src = 0;\n"
                      "            m_label.m_text = 0;\n"
                      "            m_label.m_len = 0;\n"
                      "            m_label.m_shown = 0;\n"
                      "            m_buf[0] = 0;\n"
                      "        }\n"),
    ]),
])


FEATURES["19-languages"] = ("The PSP's French, German, Italian and Spanish text in the menus, with the PSP fonts' accented letters "
                            "(Definitive mode, PSP languages imported)", [
    Hook("InterfaceObject::SetText", "0x0046E3A0", [
        Edit("languages (game/Language.h: the interface's English text -> the chosen language's, `[Content] Language` / "
             "code variable 0xE030)", fn=0x0046E3A0,
             start="        const char* text = *src;", n=1,
             enhanced="        const char* text = pmr::enh::hooks::LocalizeText(*src);\n"),
    ]),
    Hook("Gfx::FontManager::Add", "0x004BE030", [
        Edit("languages (a 0x100-entry map: the accented letters of a converted PSP sheet, or their plain letters)",
             fn=0x004BE030, insert_before="    return slot;",
             enhanced="    {\n"
                      "        const unsigned short* enhMap = 0;\n"
                      "        const void* enhGlyphs = 0;\n"
                      "        unsigned enhCount = 0;\n"
                      "        if (pmr::enh::hooks::FontLayout(slot, (int)charCase, w, h, charWidth, charHeight, glyphWidth, f->m_map,\n"
                      "                                        &enhMap, &enhGlyphs, &enhCount)) {\n"
                      "            f->m_header.m_map = enhMap;\n"
                      "            f->m_header.m_mapSize = 0x100;\n"
                      "            if (enhGlyphs) {\n"
                      "                f->m_header.m_glyphs = (FontGlyph*)enhGlyphs;\n"
                      "                f->m_header.m_glyphCount = enhCount;\n"
                      "            }\n"
                      "        }\n"
                      "    }\n"),
    ]),
    Hook("Gfx::TextureManager::Load", "0x004BA420", [
        Edit("languages (a font texture with a converted sheet in content/fonts is registered as that sheet: the PSP's "
             "512-wide layout with the accented cells)", fn=0x004BA420,
             start="        m_tex[id] = &tex;", n=1,
             enhanced="        m_tex[id] = (const TexHeader*)pmr::enh::hooks::TextureOverride(&tex, sizeof(tex), tex.m_name,\n"
                      "            (unsigned)((const char*)&tex.m_data - (const char*)&tex));\n"),
    ]),
])

FEATURES["20-dev-probe"] = ("Developer builds only (PMR_ENH_DEVELOPER): a fixed random seed (PMR_ENH_SEED) and a per-frame race "
                            "state probe (PMR_ENH_PROBE) for the frame-rate tests; release builds compile none of it", [
    Hook("RandomNumberGenerator_Init", "0x0049D4A0", [
        Edit("dev-probe (seed)", fn=0x0049D4A0, start=R(r"#if defined\(_MSC_VER\)"), end=R(r"#endif"),
             enhanced="    srand(pmr::enh::hooks::RandomSeed((unsigned int)time(0)));\n"),
    ]),
    Hook("State_Game::Heartbeat", "0x00419A40", [
        Edit("dev-probe (game/Probe.h: per kart the race code variables, the kart Thing's position, velocity, wheels on "
             "the ground and respawn timer; the active particles and the item pool's respawn timers and lifetimes)",
             fn=0x00419A40, insert_before=R(r"    char net = r->IsGamePaused\(\);"),
             enhanced="#if PMR_ENH_DEVELOPER\n"
                      "    if (C419A40_Players* enhPl = Players()) {\n"
                      "        float enhProbe[16 * 18];   // kProbeKartValues floats per kart (enhancements/game/Probe.h)\n"
                      "        int enhN = 0;\n"
                      "        for (C419A40_Kart* q = enhPl->m_2c; q && enhN < 16; q = q->m_1c) {\n"
                      "            float* v = enhProbe + enhN * 18;\n"
                      "            int id = q->GetId();\n"
                      "            const u8* t = (const u8*)q->m_44;   // the player's Thing\n"
                      "            // Only a kart (Thing_Base::m_pThingTypeData's type is the kart pool's 0x18721B16, the game's own\n"
                      "            // test in Player_PMR_TrackLogic) gets the kart-only values: in the awards ceremony the player's\n"
                      "            // Thing is the 0x150-byte Thing_Looker, whose vtable has no GetCurrentMotionState (code variable\n"
                      "            // 0x7E1 called address 0) and which ends before the kart fields.\n"
                      "            const ThingTypeData* enhTd = t ? *(const ThingTypeData* const*)(t + PMR_KART(0x10)) : 0;\n"
                      "            bool enhKart = enhTd && enhTd->m_type == 0x18721B16;\n"
                      "            v[0] = (float)id;\n"
                      "            v[1] = (float)(int)r->GetCodeVariable(0x7DA, id, 0, 0, 0);\n"
                      "            v[2] = (float)(int)r->GetCodeVariable(0x7D9, id, 0, 0, 0);\n"
                      "            v[3] = (float)(int)r->GetCodeVariable(0x7DD, id, 0, 0, 0);\n"
                      "            for (int c = 0; c < 3; c++) {\n"
                      "                v[4 + c] = t ? ((const float*)(t + PMR_KART(0x90)))[c] : 0.0f;   // Thing_Base matrix translation (pmr/KartLayout.h)\n"
                      "                v[7 + c] = t ? ((const float*)(t + PMR_KART(0xB0)))[c] : 0.0f;   // Thing_Base::m_velocity\n"
                      "            }\n"
                      "            v[10] = (float)(int)r->GetCodeVariable(0x7D1, id, 0, 0, 0);\n"
                      "            v[11] = (float)(int)r->GetCodeVariable(0x7D4, id, 0, 0, 0);\n"
                      "            v[12] = (float)(int)r->GetCodeVariable(0x804, id, 0, 0, 0);\n"
                      "            v[13] = enhKart ? (float)(int)r->GetCodeVariable(0x7E1, id, 0, 0, 0) : 0.0f;\n"
                      "            v[14] = q->IsLocal() ? 1.0f : 0.0f;\n"
                      "            v[15] = enhKart ? (float)*(const int*)(t + PMR_KART(0x5B8)) : 0.0f;   // Thing_PMR_Kart: wheels on the ground\n"
                      "            v[16] = enhKart ? (float)*(const int*)(t + PMR_KART(0x958)) : 0.0f;   // respawn timer (ms)\n"
                      "            v[17] = (float)(int)r->GetCodeVariable(0x7D2, id, 0, 0, 0);\n"
                      "            enhN++;\n"
                      "        }\n"
                      "        int enhWorld[1 + 3 * 0xA0];   // kProbeWorldValues (enhancements/game/Probe.h)\n"
                      "        int enhW = 0;\n"
                      "        if (sizeof(void*) == 4) {   // the 32-bit Game layout (src/PMR/Game.cpp)\n"
                      "            extern Game gGame;\n"
                      "            const u8* g = (const u8*)&gGame;\n"
                      "            const u32* parts = (const u32*)(g + 0xEAA30 + 0x3C);   // Game::m_particles: GetTotalActive\n"
                      "            enhWorld[enhW++] = (int)(parts[0] + parts[1] + parts[2]);\n"
                      "            for (int f = 0x170; f <= 0x174; f += 4)   // Thing_Item +0x170 respawn ms, +0x174 lifetime ms\n"
                      "                for (int i = 0; i < 0xA0; i++)   // Game +0x28AFE0: Thing_Item[0xA0], 0x190 each\n"
                      "                    enhWorld[enhW++] = *(const int*)(g + 0x28AFE0 + i * 0x190 + f);\n"
                      "            for (int i = 0; i < 0xA0; i++) {   // Thing_Base +0x30 bit 0 released, +0xD0 world tile\n"
                      "                const u8* it = g + 0x28AFE0 + i * 0x190;\n"
                      "                enhWorld[enhW++] = (*(const u32*)(it + 0x30) & 1) ? -2 : *(const int*)(it + 0xD0);\n"
                      "            }\n"
                      "        }\n"
                      "        pmr::enh::hooks::ProbeRace((int)g_iDeltaTimeMS, enhProbe, enhN, enhWorld, enhW);\n"
                      "    }\n"
                      "#endif\n"),
    ]),
])

FEATURES["21-audio-volume"] = ("Music and SFX volume 0..100 in steps of 5 on a perceptual curve (default 50), held left / right "
                               "repeats; the profile keeps the original's linear percent (game/AudioVolume.h)", [
    Hook("GameSettings_Process::SetCodeVariable / GetCodeVariable, case 0xCF / 0xD0", "0x00445AC0, 0x00446240", [
        Edit("audio-volume (the menu's fine value; the profile stores the original's percent nearest in loudness)",
             fn=0x00445AC0, insert_after="    case 0xCF:",
             enhanced="        value = pmr::enh::hooks::AudioVolumeSet(0, value);\n"),
        Edit("audio-volume", fn=0x00445AC0, insert_after="    case 0xD0:",
             enhanced="        value = pmr::enh::hooks::AudioVolumeSet(1, value);\n"),
        Edit("audio-volume (the row shows the fine value: number and bar)", fn=0x00446240, after="    case 0xCF:",
             start=R(r"        return m_\w+->m_\w+;"), n=1,
             enhanced=lambda o: o.replace("return ", "return pmr::enh::hooks::AudioVolumeGet(0, ").replace(";", ");")),
        Edit("audio-volume", fn=0x00446240, after="    case 0xD0:",
             start=R(r"        return m_\w+->m_\w+;"), n=1,
             enhanced=lambda o: o.replace("return ", "return pmr::enh::hooks::AudioVolumeGet(1, ").replace(";", ");")),
    ]),
    Hook("GameSettings_Process::ProcessAdded, a fresh profile's volumes from Settings.ini", "0x004450A0", [
        Edit("audio-volume (nothing stored: 50; a stored or Settings.ini value keeps its loudness)", fn=0x004450A0,
             insert_after="        m_pProfileData->m_sfxVolume = gINI_VolumeSoundFX;",
             enhanced="        pmr::enh::hooks::AudioVolumeProfiles(&m_pProfileData->m_musicVolume, &m_pProfileData->m_sfxVolume, false);\n"),
    ]),
    Hook("GameSettings_Process::LoadProfile, the loaded save's volumes", "0x004455F0", [
        Edit("audio-volume (a save from the original game or an older build: converted once to the nearest loudness; the original's defaults 80 / 100 -> 50 / 50)",
             fn=0x004455F0, insert_after="        if (m_state.m_loaded) {",
             enhanced="            pmr::enh::hooks::AudioVolumeProfiles(&m_pProfileData->m_volumeMusic, &m_pProfileData->m_volumeSfx, true);\n"),
    ]),
    Hook("InterfaceManager_Process::ButtonAction, actions 22 / 23 (music / SFX volume)", "0x00458F60", [
        Edit("audio-volume (steps of 5; the front end's Default sets 50)", fn=0x00458F60, after="    case 22: {",
             start="        v += d;", n=5, enhanced="        v = pmr::enh::hooks::AudioVolumeStep(0, v, d);\n"),
        Edit("audio-volume", fn=0x00458F60, after="    case 23: {",
             start="        v += d;", n=5, enhanced="        v = pmr::enh::hooks::AudioVolumeStep(1, v, d);\n"),
    ]),
    Hook("InterfaceManager_Process::ProcessInput", "0x00456370", [
        Edit("audio-volume (a held left / right repeats on the volume rows)", fn=0x00456370,
             start=R(r"            go = .*->GetButtonState\(s->m_16c, r->m_type\) == 3;"), n=1,
             enhanced=lambda o: o.replace("go = ", "go = pmr::enh::hooks::MenuButtonGo(r, r->m_actionCount ? *(const unsigned char*)r->Action(0) : 0,\n"
                                                    "                                                   ")
                                 .replace(" == 3;", ");")),
    ]),
    Hook("AudioLib_SetMasterVolume_", "0x004ADECE", [
        Edit("audio-volume (the fine value's gain goes to our mixer; the original's linear factor is 1.0 then)",
             fn=0x004ADECE, insert_after=OPEN,
             enhanced="    float enhFactor = pmr::enh::hooks::AudioMasterVolume(unused == 0, which, volume);\n"),
        Edit("audio-volume", fn=0x004ADECE, start=R(r"        Singleton<StreamingAudio>::pSingleton->SetMasterVolume\(\(float\)volume / 32767\.0f\);"),
             n=1, enhanced="        Singleton<StreamingAudio>::pSingleton->SetMasterVolume(enhFactor);\n"),
        Edit("audio-volume", fn=0x004ADECE, start=R(r"        g_sfxVolume = \(float\)volume / 32767\.0f;"),
             n=1, enhanced="        g_sfxVolume = enhFactor;\n"),
    ]),
])

FEATURES["22-cheats"] = ("Cheats (Options > Enhancements > Cheats, game/Cheats.h): unlocks as a runtime answer to the game's lock "
                          "questions (the save is never changed)", [
    Hook("EnhRealCodeVariable (new); GameSettings_Process::GetCodeVariable, the codes of GetCodeVariable_Internal", "0x00446240", [
        Edit("cheats (a code's real value, for the derived lock answers)", fn=0x00446240, insert_before=FN(0x00446240),
             enhanced="static unsigned EnhRealCodeVariable(void* s, unsigned code, unsigned index, unsigned difficulty)\n"
                      "{\n"
                      "    return ((GameSettings_Process*)s)->GetCodeVariable_Internal(code, index, 0, difficulty, 0);\n"
                      "}\n"),
        Edit("cheats (unlocks: a lock code an unlock cheat covers reads open; the profile is not changed)", fn=0x00446240,
             start="        return GetCodeVariable_Internal(code, index, c, d, e);", n=1,
             enhanced="        return pmr::enh::hooks::CheatLockValue(code, index, d, GetCodeVariable_Internal(code, index, c, d, e),\n"
                      "                                               &EnhRealCodeVariable, this);\n"),
    ]),
    Hook("State_Game::Heartbeat, the race results", "0x00419A40", [
        Edit("cheats (the results and the game's unlock rules read the profile's own lock state)", fn=0x00419A40,
             insert_after="        u32 mode = r->m_3be4;",
             enhanced="        pmr::enh::hooks::LockTruthScope enhTruth;\n"),
    ]),
])

FEATURES["23-split-screen-content"] = ("Split-screen content (Options > Enhancements > Frame Rate, game/SplitScreenContent.h): "
                                       "with 2-4 players the world keeps, spawns and runs what it does with one (draw "
                                       "distances, update steps, kart detail range, 8 karts, the level logic's player-count "
                                       "scenery cuts); Reduced and Original mode keep the original's cuts", [
    Hook("Thing_Destructible::Move_Internal, the draw-distance test", "0x004845E0", [
        Edit("split-screen-content (enhancements/game/SplitScreenContent.h: with several views the distance counts double "
             "only while the reduction applies)", fn=0x004845E0,
             start="        if (m_pThingManager->m_pViewManager && m_pThingManager->m_pViewManager->m_cameraMode > 1)", n=1,
             enhanced="        if (m_pThingManager->m_pViewManager && m_pThingManager->m_pViewManager->m_cameraMode > 1\n"
                      "            && pmr::enh::hooks::SplitScreenCut(pmr::enh::hooks::kSplitDestructibleLod))\n"),
    ]),
    Hook("Tiles_Process::RenderQuadrantManagedTile, the destructible preview's radius", "0x0045BD20", [
        Edit("split-screen-content (enhancements/game/SplitScreenContent.h)", fn=0x0045BD20,
             start="                if (pl && pl->m_cameraMode > 1)", n=1,
             enhanced="                if (pl && pl->m_cameraMode > 1 && pmr::enh::hooks::SplitScreenCut(pmr::enh::hooks::kSplitDestructibleShow))\n"),
    ]),
    Hook("Particles_Process::MoveParticleGX, the emitter's update step", "0x00463D50", [
        Edit("split-screen-content (enhancements/game/SplitScreenContent.h; a mode below 2, no split, keeps the original "
             "test)", fn=0x00463D50, start="        if (m_view && m_view->m_mode != 1)", n=1,
             enhanced="        if (m_view && m_view->m_mode != 1\n"
                      "            && (m_view->m_mode < 2 || pmr::enh::hooks::SplitScreenCut(pmr::enh::hooks::kSplitParticleUpdate)))\n"),
    ]),
    Hook("Thing_PMR_Kart::PreMove_Internal, the near-camera detail range", "0x00426080", [
        Edit("split-screen-content (enhancements/game/SplitScreenContent.h: the 1-player range with several views)",
             fn=0x00426080, start="    switch (m_18->m_pViewManager->m_504)", n=1,
             enhanced="    int enhViews = m_18->m_pViewManager->m_504;\n"
                      "    if (enhViews > 1 && !pmr::enh::hooks::SplitScreenCut(pmr::enh::hooks::kSplitKartDetail))\n"
                      "        enhViews = 1;\n"
                      "    switch (enhViews)\n"),
    ]),
    Hook("State_ProgressionManager::LoadWorldProcess, state 7 (the race's kart limit)", "0x0041C9F0", [
        Edit("split-screen-content (enhancements/game/SplitScreenContent.h: 8 karts with several humans too)", fn=0x0041C9F0,
             start="                if (cnt > 1)", n=2,
             enhanced="                lim = pmr::enh::hooks::RaceKartLimit(cnt);\n"),
    ]),
    Hook("Triggers_Process::TestConditions / TestValueCheck, the level logic's human count", "0x004524A0", [
        Edit("split-screen-content (the single-player-only test, defined before TestValueCheck)", fn=0x004524A0,
             insert_before=FN(0x004524A0),
             enhanced="static bool EnhSinglePlayerOnlyList(const C4526C0_CondList* list, int depth);\n"),
        Edit("split-screen-content (enhancements/game/SplitScreenContent.h: a list marks whether it is the single-player "
             "pellet cinecam's)", fn=0x004524A0, insert_after=OPEN,
             enhanced="    pmr::enh::hooks::LevelConditionScope enhScope(EnhSinglePlayerOnlyList(list, 0));\n"),
        Edit("split-screen-content (the code variable a level condition queries; a list that tests network play or the "
             "cinecam option is the single-player pellet cinecam)", fn=0x004512C0, insert_before=FN(0x004512C0),
             enhanced="static unsigned EnhLevelCode(const C4526C0_Bound* v)\n"
                      "{\n"
                      "    return *(const unsigned*)((const u8*)v + PMR_VIEW_SIZE(8, 0x10));   // TACScript_A_CodeVariable +0x8\n"
                      "}\n"
                      "// The list, or a list nested in it (condition types 7-9), tests network play or the cinecam option.\n"
                      "static bool EnhSinglePlayerOnlyList(const C4526C0_CondList* list, int depth)\n"
                      "{\n"
                      "    for (u32 i = 0; list && depth < 8 && i < list->m_count; i++) {\n"
                      "        const C4526C0_CondItem* c = &list->m_items[i];\n"
                      "        const C4526C0_ValueCmp* v = (const C4526C0_ValueCmp*)c->m_arg;\n"
                      "        if (c->m_type == 5 && v && v->m_lkind == 1 && v->m_left\n"
                      "            && pmr::enh::hooks::LevelCodeSinglePlayerOnly(EnhLevelCode(v->m_left)))\n"
                      "            return true;\n"
                      "        if (c->m_type >= 7 && c->m_type <= 9 && EnhSinglePlayerOnlyList((const C4526C0_CondList*)c->m_arg, depth + 1))\n"
                      "            return true;\n"
                      "    }\n"
                      "    return false;\n"
                      "}\n"),
        Edit("split-screen-content (enhancements/game/SplitScreenContent.h: Full, the human count reads 1)", fn=0x004512C0,
             insert_after="            m_sink->QueryCodeVariable(d->m_left, f, &lhs, 0);",
             enhanced="            lhs = pmr::enh::hooks::LevelCodeValue(EnhLevelCode(d->m_left), lhs);\n"),
        Edit("split-screen-content", fn=0x004512C0,
             insert_after="            m_sink->QueryCodeVariable(d->m_right, f, &rhs, 0);",
             enhanced="            rhs = pmr::enh::hooks::LevelCodeValue(EnhLevelCode(d->m_right), rhs);\n"),
    ]),
])

def touched_paths(root):
    return sorted({resolve_path(root, h) for _, hooks in FEATURES.values() for h in hooks})


def patched_files(root, feature_names, base_includes=True):
    """{path: (base, patched)}: base = original (+ include block), patched = base + the features."""
    out = {}
    for name in feature_names:
        for h in FEATURES[name][1]:
            path = resolve_path(root, h)
            if path not in out:
                with open(os.path.join(root, path), newline="") as f:
                    orig = f.read()
                base = with_include(orig) if base_includes else orig
                out[path] = (base, base)
            base, cur = out[path]
            out[path] = (base, apply_edits(cur, h.edits))
    for path in NO_LINE_RESTORE & set(out):
        out[path] = tuple(strip_line_restores(t) for t in out[path])
    return out


# Globals, members and address-named functions in enhanced code, looked up in the patched file and the headers it
# includes directly with quotes (qualified names such as Gfx::GFX_Base::m_pDisplay come from headers and are left to
# the compile).
_NAME_RX = re.compile(r"(?<!::)\b(?:g_\w+|m_\w+|[A-Za-z]\w*_[0-9A-F]{6})\b")
_INCLUDE_RX = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def with_direct_headers(root, path, text):
    for inc in _INCLUDE_RX.findall(text):
        for base in (os.path.dirname(os.path.join(root, path)), os.path.join(root, "include"), os.path.join(root, "src")):
            hp = os.path.join(base, inc)
            if os.path.isfile(hp):
                with open(hp, newline="") as f:
                    text += "\n" + f.read()
                break
    return text


def name_problems(root):
    problems = []
    for fname, (_, hooks) in sorted(FEATURES.items()):
        for h in hooks:
            path = resolve_path(root, h)
            with open(os.path.join(root, path), newline="") as f:
                orig = with_direct_headers(root, path, f.read())
            used = set()
            for e in h.edits:
                if not callable(e.enhanced):
                    used |= set(_NAME_RX.findall(e.enhanced))
            for n in sorted(used):
                if not n.startswith("g_enh") and re.search(r"\b" + re.escape(n) + r"\b", orig) is None:
                    problems.append(f"{fname}: {path}: '{n}' (used by the enhanced code) is not in the file")
    return problems


def header(root, name):
    title, hooks = FEATURES[name]
    lines = [f"Enhanced build hook set {name}: {title}.", "",
             "Applies to the decomp repository (git apply / patch -p1). Every change is inside",
             "#ifdef PMR_ENHANCED with the original code as the #else branch, so the matching build",
             "is unchanged. Apply 00-includes.patch first. Generated by enhancements/hooks/hooks.py.", ""]
    for h in hooks:
        lines.append(f"  {resolve_path(root, h)}: {h.function} ({h.address})")
        for e in h.edits:
            lines.append(f"    ENH-HOOK: {e.tag}")
    return "\n".join(lines) + "\n\n"


def table(root):
    rows = ["| Patch | Source file | Function (address) | ENH-HOOK |", "| --- | --- | --- | --- |"]
    for name in sorted(FEATURES):
        for h in FEATURES[name][1]:
            tags = []
            for e in h.edits:
                for t in e.tag.split(" (")[0].split(", "):
                    if t not in tags:
                        tags.append(t)
            rows.append(f"| {name[:2]} | `{resolve_path(root, h)}` | {h.function} ({h.address}) | {', '.join(tags)} |")
    return "\n".join(rows) + "\n"


def main(argv):
    if len(argv) < 2 or argv[0] not in ("check", "generate", "apply", "table"):
        print(__doc__)
        return 2
    cmd, root = argv[0], argv[1]
    names = sorted(FEATURES)
    if cmd == "check":
        bad = 0
        for n in names:
            try:
                patched_files(root, [n])
            except SystemExit as e:
                bad += 1
                print(f"{n}: {e}")
        if bad:
            return 1
        patched_files(root, names)
        problems = name_problems(root)
        for p in problems:
            print(p)
        if problems:
            return 1
        print(f"ok: {len(names)} hook sets match {root}")
        return 0
    if cmd == "table":
        sys.stdout.write(table(root))
        return 0
    if cmd == "apply":
        dest = argv[2]
        for path, (_, new) in patched_files(root, names).items():
            os.makedirs(os.path.dirname(os.path.join(dest, path)), exist_ok=True)
            with open(os.path.join(dest, path), "w", newline="") as f:
                f.write(new)
        return 0
    out = argv[2] if len(argv) > 2 else os.path.dirname(os.path.abspath(__file__))
    text = ("Enhanced build hook set 00-includes: the HookApi include for every file the hook sets touch.\n\n"
            "Apply this first; then any combination of the NN-*.patch files. Generated by\n"
            "enhancements/hooks/hooks.py.\n\n")
    for path in touched_paths(root):
        with open(os.path.join(root, path), newline="") as f:
            old = f.read()
        inc = with_include(old)
        if path in NO_LINE_RESTORE:
            inc = strip_line_restores(inc)
        text += "".join(difflib.unified_diff(old.splitlines(keepends=True), inc.splitlines(keepends=True),
                                             "a/" + path, "b/" + path, n=3))
    with open(os.path.join(out, "00-includes.patch"), "w", newline="") as f:
        f.write(text)
    print("wrote 00-includes.patch")
    for n in names:
        text = header(root, n)
        for path, (old, new) in sorted(patched_files(root, [n]).items()):
            text += "".join(difflib.unified_diff(old.splitlines(keepends=True), new.splitlines(keepends=True),
                                                 "a/" + path, "b/" + path, n=3))
        with open(os.path.join(out, n + ".patch"), "w", newline="") as f:
            f.write(text)
        print("wrote", n + ".patch")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
