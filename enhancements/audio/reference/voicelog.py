#!/usr/bin/env python3
"""Per-effect pan / volume of a running game against FMOD 3.75.

  voicelog.py cases VOICES.LOG CASES.TXT          the distinct (volume, pan, master) of the mono effects in the log,
                                                  one "vol pan master" line each: the input of fmodref.exe (FMCASES=)
  voicelog.py compare VOICES.LOG FMODREF.TXT      every logged segment's gains against the real FMOD's at the same
                                                  operating point (fmodref.exe's "case" lines)
  voicelog.py model [--mono] FMODREF.TXT...       int_model (the law audio/Mixer.cpp applies) against every case
                                                  fmodref.exe measured on its mono sample (--mono:
                                                  FSOUND_SPEAKERMODE_MONO runs); mixcheck.cpp runs the same files
                                                  through the C++ mixer itself, stereo sources too

VOICES.LOG is a developer build's PMR_ENH_AUDIO_LOG (audio/Fsound.cpp): one "seg" line per run of mix blocks in which a
voice kept its sample, volume, pan and master volume, with the sums of squares of its source and of what it added to
each output side. The gain the mixer applied to a side is sqrt(out / in). fmodref.exe plays a full-scale (32767) DC
sample at each case with the game's own fmod.dll and reads the int16 output: FMOD's gain is that output / 32767.
"""
import collections
import math
import re
import sys


def segs(path):
    out = []
    for line in open(path):
        if not line.startswith("seg "):
            continue
        p = line.split()
        out.append(dict(start=int(p[1]), frames=int(p[2]), voice=int(p[3][1:]), sample=int(p[4][1:]), ch=int(p[5][2:]),
                        vol=int(p[7]), pan=int(p[9]), master=int(p[11]), inL=float(p[13]), inR=float(p[14]),
                        outL=float(p[16]), outR=float(p[17])))
    return out


def cmd_cases(log, dst):
    keys = sorted({(s["vol"], s["pan"], s["master"]) for s in segs(log) if s["ch"] == 1 and s["inL"] > 0})
    with open(dst, "w") as f:
        for k in keys:
            f.write("%d %d %d\n" % k)
    print(f"{len(keys)} operating points -> {dst}")


def pan_steps(pan, mono=False):
    """FMOD 3.75's pan table: each side's gain at volume 255 in 1/256 steps, floor(256 * law) = isqrt(256 * x);
    FSOUND_STEREOPAN (pan < 0) 255 on both sides; FSOUND_SPEAKERMODE_MONO plays every voice at pan 128."""
    if mono:
        pan = 128
    if pan < 0:
        return 255, 255
    pan = min(pan, 255)
    return math.isqrt(256 * (255 - pan)), math.isqrt(256 * pan)


def gain_steps(vol, pan, master=255, mono=False):
    """FMOD 3.75's integer gain per side, out of 256 (audio/Mixer.cpp VoiceSteps): the channel volume vol * master /
    255 truncated, then the pan table times that / 255 truncated; volume and master clamped to 0..255."""
    vol, master = min(max(vol, 0), 255), min(max(master, 0), 255)
    v = vol * master // 255
    return tuple(g * v // 255 for g in pan_steps(pan, mono))


def int_model(vol, pan, master=255, mono=False):
    """The int16 FMOD writes for a full-scale (32767) DC sample: 32767 times the gain / 256, truncated."""
    return tuple(32767 * g // 256 for g in gain_steps(vol, pan, master, mono))


def case_model(key, mono=False):
    """int_model for one of fmodref.exe's cases (vol, pan, master) on its mono sample: pan -2 = no SetPan, FMOD's
    default 128 for a mono sound."""
    vol, pan, master = key
    return int_model(vol, 128 if pan == -2 else pan, master, mono)


def steps_of(out):
    """The integer gain (out of 256) behind an int16 output of a full-scale sample: the one G with
    floor(32767 * G / 256) == out (unique, 32767 / 256 > 1); None if there is none (a misread block)."""
    out = int(round(out))
    g = -(-out * 256 // 32767)
    return g if 32767 * g // 256 == out else None


def read_cases(path):
    """fmodref.exe's "case" lines: {(vol, pan, master): (L, R)} (int16 outputs)."""
    raw = {}
    for line in open(path):
        m = re.match(r"case (-?\d+) (-?\d+) -1 -1 (\d+) -> (-?[\d.]+) (-?[\d.]+)", line)
        if m:
            raw[(int(m.group(1)), int(m.group(2)), int(m.group(3)))] = (float(m.group(4)), float(m.group(5)))
    return raw


def cmd_model(paths, mono):
    total = bad = 0
    for path in paths:
        raw = read_cases(path)
        model = lambda k: case_model(k, mono)
        miss = sorted(k for k, v in raw.items() if model(k) != v)
        total += len(raw)
        bad += len(miss)
        print(f"{path}: {len(raw)} cases, int_model exact at {len(raw) - len(miss)}, not at {len(miss)}"
              + (f": {[(k, raw[k], model(k)) for k in miss[:6]]}" if miss else ""))
    print(f"all: {total} cases, {bad} not exact")
    return 1 if bad else 0


def cmd_compare(log, ref):
    raw = read_cases(ref)
    fmod = {k: (v[0] / 32767.0, v[1] / 32767.0) for k, v in raw.items()}
    exact = [k for k in raw if case_model(k) == raw[k]]
    print(f"FMOD 3.75 measured at {len(raw)} operating points: the integer model (int_model, Mixer.cpp's law) gives "
          f"exactly its output at {len(exact)}; not: {sorted(set(raw) - set(exact))[:8]}")
    S = segs(log)
    rate = 44100.0
    mono = [s for s in S if s["ch"] == 1 and s["inL"] > 0]
    other = [s for s in S if not (s["ch"] == 1 and s["inL"] > 0)]
    tot = sum(s["frames"] for s in mono)
    print(f"{len(S)} segments; mono effects: {len(mono)} segments, {tot / rate:.1f} voice-seconds, "
          f"{len({s['sample'] for s in mono})} samples; other (stereo samples, streams, silent): {len(other)} segments, "
          f"{sum(s['frames'] for s in other) / rate:.1f} voice-seconds, pans {sorted({s['pan'] for s in other})[:6]}")
    # where the effects sit: time-weighted pan distribution
    bins = collections.Counter()
    for s in mono:
        p = s["pan"]
        b = "centre 128" if p == 128 else ("left 0-63" if p < 64 else "left 64-127" if p < 128 else
                                           "right 129-191" if p < 192 else "right 192-255")
        bins[b] += s["frames"]
    print("pan (time-weighted): " + ", ".join(f"{b} {100.0 * n / tot:.1f} %" for b, n in sorted(bins.items())))
    panned = {s["sample"] for s in mono if s["pan"] != 128}
    print(f"samples played off centre: {len(panned)}; pan range {min(s['pan'] for s in mono)} .. "
          f"{max(s['pan'] for s in mono)}; volume range {min(s['vol'] for s in mono)} .. {max(s['vol'] for s in mono)}; "
          f"master {sorted({s['master'] for s in mono})}")
    mono_mode = any(line.startswith("mono 1") for line in open(log))
    if mono_mode:
        print("note: the run switched to FSOUND_SPEAKERMODE_MONO; segments are compared as stereo")

    def measured(s):
        return (math.sqrt(s["outL"] / s["inL"]) if s["inL"] > 0 else 0.0,
                math.sqrt(s["outR"] / s["inR"]) if s["inR"] > 0 else 0.0)

    # 1. the mixer applied the integer law (measured from its own sums of squares), effects and stereo sounds alike
    worst_law, nlaw = 0.0, 0
    for s in S:
        if s["inL"] <= 0 and s["inR"] <= 0:
            continue
        ml, mr = measured(s)
        gl, gr = (g / 256.0 for g in gain_steps(s["vol"], s["pan"], s["master"]))
        worst_law = max(worst_law, abs(ml - gl) if s["inL"] > 0 else 0.0, abs(mr - gr) if s["inR"] > 0 else 0.0)
        nlaw += 1
    print(f"measured gains vs the integer law (Mixer.cpp VoiceSteps / 256), {nlaw} segments with sound: "
          f"max |difference| {worst_law:.2e}")
    # 2. against the real FMOD 3.75 at the same operating point: its integer gain, recovered from its int16 output
    missing = [s for s in mono if (s["vol"], s["pan"], s["master"]) not in raw]
    unread = sorted(k for k, v in raw.items() if steps_of(v[0]) is None or steps_of(v[1]) is None)
    if unread:
        print(f"operating points whose output is no integer gain (misread blocks: measure again): {unread[:8]}")
    errs, worst, step_diff, int16_diff, n = [], (0.0, None), 0, 0, 0
    for s in mono:
        key = (s["vol"], s["pan"], s["master"])
        if key not in raw or key in unread:
            continue
        fl, fr = (steps_of(o) / 256.0 for o in raw[key])
        ml, mr = measured(s)
        e = max(abs(ml - fl), abs(mr - fr))
        errs.append((e, s["frames"]))
        if e >= worst[0]:
            worst = (e, (key, ml * 256, mr * 256, fl * 256, fr * 256))
        if round(ml * 256) != round(fl * 256) or round(mr * 256) != round(fr * 256):
            step_diff += 1
        # a full-scale sample at our gain, truncated to int16 as FMOD does, against FMOD's int16 output
        if (math.floor(32767 * ml + 1e-9), math.floor(32767 * mr + 1e-9)) != tuple(int(o) for o in raw[key]):
            int16_diff += 1
        n += s["frames"]
    if not n:
        print("no FMOD reference for these operating points")
        return 1
    print(f"against FMOD 3.75 ({len(raw)} operating points measured; {len(missing)} segments without one; "
          f"{len(errs)} segments, {n / rate:.1f} voice-seconds compared):")
    print(f"  segments whose gain is another 1/256 step than FMOD's: {step_diff}; whose full-scale int16 differs: "
          f"{int16_diff}")
    print(f"  |our measured gain - FMOD's gain| max {worst[0]:.2e} (at vol/pan/master {worst[1][0]}: ours L "
          f"{worst[1][1]:.6f} R {worst[1][2]:.6f} / 256, FMOD L {worst[1][3]:.0f} R {worst[1][4]:.0f} / 256), "
          f"time-weighted mean {sum(e * f for e, f in errs) / n:.2e}")
    return 1 if step_diff or int16_diff or missing else 0


def main(argv):
    if len(argv) == 3 and argv[0] == "cases":
        return cmd_cases(argv[1], argv[2]) or 0
    if len(argv) == 3 and argv[0] == "compare":
        return cmd_compare(argv[1], argv[2])
    if len(argv) >= 2 and argv[0] == "model":
        mono = "--mono" in argv
        return cmd_model([a for a in argv[1:] if a != "--mono"], mono)
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
