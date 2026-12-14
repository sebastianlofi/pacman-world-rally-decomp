#!/usr/bin/env python3
"""Frame-rate integration test, comparison part (tests/fps/README.md).

    fps_compare.py [--table] REF.txt REF2.txt RUN.txt [RUN.txt ...]

Each file is a PMR_ENH_PROBE log (game/Probe.h: one line per 250 ms of game time plus "ev" lines at frame
resolution) of the same scenario (a drive script, a course, PMR_ENH_SEED fixed). REF / REF2 are two runs at the
reference rate (60 fps): their difference is the run-to-run noise the tolerances are built from. Prints the
measured values and pass / fail per check for every RUN against REF; --table also prints one row per run (the
values that matter for the notes)."""
import math, re, statistics, sys

LINE = re.compile(r"wall (\d+) game (\d+) frames (\d+) dt (-?\d+) (-?\d+) ([\d.]+) zero (\d+) karts (\d+)"
                  r"(?: parts ([\d.]+) hidden (\d+))?(.*)")
KART = re.compile(r"k(-?\d+)(\*?) pos (-?\d+) lap (-?\d+) t (-?\d+) xyz (\S+) (\S+) (\S+) v (\S+) turbo (-?\d+) wpn (-?\d+) "
                  r"slide (-?\d+) anim (-?\d+)(?: air (-?\d+) resp (-?\d+))?( NONFINITE)?")
EV = re.compile(r"ev wall (\d+) game (\d+) (.*)")


def num(s):
    try:
        return float(s)
    except ValueError:
        return float("nan")


def load(path):
    rows, events = [], []
    for l in open(path, errors="replace"):
        l = l.strip()
        m = EV.match(l)
        if m:
            events.append((int(m.group(1)), int(m.group(2)), m.group(3)))
            continue
        m = LINE.match(l)
        if not m:
            continue
        wall, game, frames, dmin, dmax, dmean, zero, n, parts, hidden, rest = m.groups()
        karts = {}
        for k in KART.finditer(rest):
            kid, local, pos, lap, t, x, y, z, v, turbo, wpn, slide, anim, air, resp, bad = k.groups()
            karts[int(kid)] = dict(local=bool(local), pos=int(pos), lap=int(lap), t=int(t), xyz=(num(x), num(y), num(z)),
                                   v=num(v), turbo=int(turbo), wpn=int(wpn), slide=int(slide), anim=int(anim),
                                   air=int(air or 0), resp=int(resp or 0), bad=bool(bad))
        rows.append(dict(wall=int(wall), game=int(game), frames=int(frames), dmin=int(dmin), dmax=int(dmax),
                         dmean=float(dmean), zero=int(zero), parts=float(parts) if parts else None,
                         hidden=int(hidden) if hidden else None, karts=karts))
    return rows, events


def finite(v):
    return isinstance(v, (int, float)) and math.isfinite(v)


def spans(events, rx):
    """(key, start wall, start game, end wall, end game, start value) of each on -> off span of the events matching
    rx (a regex with the kart / item key as group 1 and the value as group 2; a value > 0 is "on")."""
    open_, out = {}, []
    for wall, game, what in events:
        m = rx.fullmatch(what)
        if not m:
            continue
        key, val = m.group(1), int(m.group(2))
        if val > 0 and key in open_:   # armed again before it ran out (a timer reset, the next script's lifetime)
            w0, g0, v0 = open_.pop(key)
            out.append((key, w0, g0, wall, game, v0))
        if val > 0:
            open_[key] = (wall, game, val)
        elif key in open_:
            w0, g0, v0 = open_.pop(key)
            out.append((key, w0, g0, wall, game, v0))
    return out


def median(xs):
    return statistics.median(xs) if xs else None


def measure(data):
    """Values per run, keyed by name; race time (player's 0x7DD) is the common clock between runs."""
    rows, events = data
    out = {}
    local = next((kid for r in rows for kid, k in r["karts"].items() if k["local"]), None)
    if local is None or not rows:
        return out
    # Frame statistics (whole run) and the measured rate.
    fr = sum(r["frames"] for r in rows)
    out["fps"] = fr * 1000.0 / max(1, rows[-1]["wall"] - rows[0]["wall"])
    out["dt_min"] = min(r["dmin"] for r in rows)
    out["dt_max"] = max(r["dmax"] for r in rows)
    out["dt_zero_frames"] = sum(r["zero"] for r in rows)
    out["nonfinite_lines"] = sum(1 for r in rows for k in r["karts"].values() if k["bad"])
    out["nonfinite_events"] = sum(1 for e in events if e[2].endswith(" NONFINITE"))
    # Race start: the "race start" event (frame resolution), else the first line where the player's timer runs.
    race = [r for r in rows if local in r["karts"] and r["karts"][local]["t"] > 0]
    if not race:
        return out
    start = race[0]
    first = rows[0]
    rs = next((e for e in events if e[2] == "race start"), None)
    # Countdown (the 3-2-1 start lights, a HUD animation): probe start (end of loading) -> the race timer runs.
    out["countdown_game_ms"] = (rs[1] if rs else start["game"]) - first["game"]
    out["countdown_wall_ms"] = (rs[0] if rs else start["wall"]) - first["wall"]
    # Clock: race timer against wall clock and game time over up to 60 s of race.
    end = next((r for r in race if r["karts"][local]["t"] - start["karts"][local]["t"] >= 60000), race[-1])
    dt_race = end["karts"][local]["t"] - start["karts"][local]["t"]
    out["race_vs_wall"] = dt_race / max(1, end["wall"] - start["wall"])
    out["race_vs_game"] = dt_race / max(1, end["game"] - start["game"])
    # Player kart: distance travelled and speed at race times 10 / 30 / 60 s; top speed; time to 95 % of it.
    dist, prev, top = 0.0, None, 0.0
    by_t = []
    for r in race:
        k = r["karts"][local]
        if prev is not None and all(map(finite, prev + k["xyz"])):
            dist += math.dist(prev, k["xyz"])
        prev = k["xyz"]
        by_t.append((k["t"] - start["karts"][local]["t"], dist, k["v"], k["turbo"]))
        if finite(k["v"]):
            top = max(top, k["v"])
    for T in (10000, 30000, 60000):
        hit = next((b for b in by_t if b[0] >= T), None)
        if hit:
            out[f"dist_{T // 1000}s"] = hit[1]
            out[f"speed_{T // 1000}s"] = hit[2]
    out["top_speed"] = top
    t95 = next((b[0] for b in by_t if b[2] >= 0.95 * top), None)
    if t95 is not None:
        out["time_to_95pct_top_ms"] = t95
    # CPU karts (driven by the AI, so the same at every rate if the logic is): mean distance travelled at race
    # time 10 / 30 / 60 s, the median of their speeds there, their top speed.
    cdist, cprev, ctop = {}, {}, 0.0
    cby_t = []
    for r in race:
        for kid, k in r["karts"].items():
            if k["local"]:
                continue
            if kid in cprev and all(map(finite, cprev[kid] + k["xyz"])):
                cdist[kid] = cdist.get(kid, 0.0) + math.dist(cprev[kid], k["xyz"])
            cprev[kid] = k["xyz"]
            if finite(k["v"]):
                ctop = max(ctop, k["v"])
        cby_t.append((r["karts"][local]["t"] - start["karts"][local]["t"], dict(cdist),
                      [k["v"] for k in r["karts"].values() if not k["local"]]))
    for T in (10000, 30000, 60000):
        hit = next((b for b in cby_t if b[0] >= T), None)
        if hit and hit[1]:
            out[f"cpu_dist_{T // 1000}s"] = statistics.mean(hit[1].values())
    for lo, hi in ((0, 10000), (10000, 30000), (30000, 60000)):   # mean CPU speed over race-time windows
        vs = [v for b in cby_t if lo <= b[0] < hi for v in b[2] if finite(v)]
        if vs:
            out[f"cpu_speed_{lo // 1000}_{hi // 1000}s"] = statistics.mean(vs)
    out["cpu_top_speed"] = ctop
    cair = [s for s in spans(events, re.compile(r"k(-?\d+) air (\d+).*")) if s[4] - s[2] < 1500]
    if cair:
        out["cpu_air_ms_median"] = median([s[4] - s[2] for s in cair])
        out["cpu_air_count"] = len(cair)
    cturbo = spans(events, re.compile(r"k(-?\d+) turbo (\d+)"))
    if cturbo:
        out["cpu_turbo_ms_median"] = median([s[4] - s[2] for s in cturbo])
        out["cpu_turbo_wall_ms_median"] = median([s[3] - s[1] for s in cturbo])
    # Frame-resolution spans from the events: air time, turbo (drift boost / item), respawn timers, item boxes.
    lk = re.escape(str(local))
    air = spans(events, re.compile(r"k(" + lk + r")\* air (\d+).*"))
    hops = [s for s in air if s[4] - s[2] < 1500]
    out["air_count"] = len(air)
    if hops:
        out["hop_air_ms_median"] = median([s[4] - s[2] for s in hops])
        out["hop_air_wall_ms_median"] = median([s[3] - s[1] for s in hops])
    longer = [s[4] - s[2] for s in air if s[4] - s[2] >= 1500]
    if longer:
        out["jump_air_ms_max"] = max(longer)
    turbo = spans(events, re.compile(r"k(" + lk + r")\* turbo (\d+)"))
    if turbo:
        out["turbo_spans"] = len(turbo)
        out["turbo_ms_median"] = median([s[4] - s[2] for s in turbo])
        out["turbo_wall_ms_median"] = median([s[3] - s[1] for s in turbo])
    out["turbo_ms"] = sum(s[4] - s[2] for s in turbo) if turbo else 250 * sum(1 for b in by_t if b[3])
    # Respawn timer (all karts): the wall-clock time from arming to 0, per ms it was armed with (1.0 = right).
    resp = spans(events, re.compile(r"k(-?\d+)\*? respawn (\d+)"))
    out["respawns"] = len(resp)
    if resp:
        out["respawn_wall_ratio"] = median([(s[3] - s[1]) / s[5] for s in resp])
    # Item boxes (Thing_Item pool): hidden -> shown again, wall-clock time per ms of the respawn delay; items with a
    # lifetime (a box's waiting script, dropped items): wall-clock time per ms of the lifetime, spans that ran out
    # (an item collected or released early ends its span sooner, so the median is taken).
    items = spans(events, re.compile(r"item (\d+) respawn (\d+)"))
    out["item_respawns"] = len(items)
    if items:
        out["item_respawn_wall_ratio"] = median([(s[3] - s[1]) / s[5] for s in items])
        out["item_respawn_game_ratio"] = median([(s[4] - s[2]) / s[5] for s in items])
    boxes = spans(events, re.compile(r"tile (\d+) hidden (\d+)"))
    out["item_box_respawns"] = len(boxes)
    if boxes:
        out["item_box_hidden_wall_ms"] = median([s[3] - s[1] for s in boxes])
        out["item_box_hidden_game_ms"] = median([s[4] - s[2] for s in boxes])
    life = [s for s in spans(events, re.compile(r"item (\d+) life (\d+)")) if s[5] >= 200]
    out["item_lifetimes"] = len(life)
    if life:
        out["item_life_wall_ratio"] = median([(s[3] - s[1]) / s[5] for s in life])
        out["item_life_game_ratio"] = median([(s[4] - s[2]) / s[5] for s in life])
    # Particles: the active count is emission rate x lifetime; its mean over race 5..60 s.
    parts = [r["parts"] for r in race
             if r["parts"] is not None and 5000 <= r["karts"][local]["t"] - start["karts"][local]["t"] <= 60000]
    if parts:
        out["particles_mean"] = statistics.mean(parts)
    # CPU karts: first lap time (race time at the lap event), race position, stuck, out of bounds.
    laps = {}
    for wall, game, what in events:
        m = re.fullmatch(r"k(-?\d+) lap (\d+) t (-?\d+)", what)
        if m and int(m.group(2)) > 0:
            laps.setdefault(int(m.group(1)), []).append(int(m.group(3)))
    first_laps = [v[0] for v in laps.values() if v and v[0] > 0]
    if first_laps:
        out["cpu_first_lap_ms_median"] = median(first_laps)
    at60 = next((r for r in race if r["karts"][local]["t"] - start["karts"][local]["t"] >= 60000), None)
    if at60:
        cpus = [kid for kid, k in at60["karts"].items() if not k["local"]]
        out["cpu_count"] = len(cpus)
        t50 = next((r for r in race if r["karts"][local]["t"] - start["karts"][local]["t"] >= 50000), None)
        stuck = 0
        for kid in cpus:
            if t50 and kid in t50["karts"] and math.dist(t50["karts"][kid]["xyz"], at60["karts"][kid]["xyz"]) < 1.0:
                stuck += 1
        out["cpu_stuck"] = stuck
        out["player_pos_60s"] = at60["karts"][local]["pos"]
        out["cpu_lap_sum_60s"] = sum(at60["karts"][kid]["lap"] for kid in cpus)
    # Out of bounds: a kart far below where every kart started (fell through the world), or non-finite.
    y0 = [k["xyz"][1] for k in start["karts"].values() if finite(k["xyz"][1])]
    if y0:
        floor = min(y0) - 2000.0
        oob = set()
        for r in race:
            for kid, k in r["karts"].items():
                if not finite(k["xyz"][1]) or k["xyz"][1] < floor:
                    oob.add(kid)
        out["karts_out_of_bounds"] = len(oob)
    return out


# Checks: (name, kind, floor tolerance). kind "rel": |run - ref| <= max(floor, 3 * noise) as a fraction of ref;
# "abs": the same in absolute units; "absmax1": |run - 1| <= floor; "eq0": must be 0.
CHECKS = [
    ("race_vs_wall", "absmax1", 0.005),      # race timer within 0.5 % of the wall clock
    ("race_vs_game", "absmax1", 0.005),
    ("countdown_wall_ms", "rel", 0.03),
    ("dist_10s", "rel", 0.05), ("dist_30s", "rel", 0.05), ("dist_60s", "rel", 0.05),
    ("speed_10s", "rel", 0.10), ("speed_30s", "rel", 0.10), ("speed_60s", "rel", 0.10),
    ("top_speed", "rel", 0.05),
    ("time_to_95pct_top_ms", "rel", 0.15),
    ("cpu_dist_10s", "rel", 0.05), ("cpu_dist_30s", "rel", 0.05), ("cpu_dist_60s", "rel", 0.05),
    ("cpu_speed_0_10s", "rel", 0.05), ("cpu_speed_10_30s", "rel", 0.05), ("cpu_speed_30_60s", "rel", 0.05),
    ("cpu_top_speed", "rel", 0.05),
    ("cpu_air_ms_median", "rel", 0.15),
    ("cpu_turbo_ms_median", "rel", 0.10),
    ("cpu_turbo_wall_ms_median", "rel", 0.10),
    ("hop_air_ms_median", "rel", 0.10),
    ("hop_air_wall_ms_median", "rel", 0.10),
    ("turbo_ms_median", "rel", 0.10),
    ("turbo_ms", "abs", 750),
    ("respawn_wall_ratio", "rel", 0.05),
    ("item_respawn_wall_ratio", "absmax1", 0.05),
    ("item_box_hidden_wall_ms", "rel", 0.05),
    ("item_life_wall_ratio", "rel", 0.05),
    ("particles_mean", "rel", 0.25),
    ("cpu_first_lap_ms_median", "rel", 0.05),
    ("player_pos_60s", "abs", 2),
    ("cpu_lap_sum_60s", "abs", 2),
    ("cpu_stuck", "eq0", 0),
    ("karts_out_of_bounds", "eq0", 0),
    ("nonfinite_lines", "eq0", 0),
    ("nonfinite_events", "eq0", 0),
]


def compare(ref, ref2, run):
    rows = []
    for name, kind, floor in CHECKS:
        a, b, c = ref.get(name), ref2.get(name), run.get(name)
        if c is None:
            rows.append((name, c, a, "n/a", "NO REF" if a is None else "MISSING"))
            continue
        if not finite(c):
            rows.append((name, c, a, "finite", "FAIL"))
        elif kind == "absmax1":
            ok = abs(c - 1.0) <= floor
            rows.append((name, c, a, f"|x-1|<={floor}", "PASS" if ok else "FAIL"))
        elif kind == "eq0":
            rows.append((name, c, a, "== 0", "PASS" if c == 0 else "FAIL"))
        elif a is None:
            rows.append((name, c, a, "n/a", "NO REF"))
        else:
            noise = abs(a - b) if b is not None else 0.0
            if kind == "rel":
                tol = max(floor * abs(a), 3 * noise)
            else:
                tol = max(floor, 3 * noise)
            rows.append((name, c, a, f"+-{tol:.3g}", "PASS" if abs(c - a) <= tol else "FAIL"))
    return rows


def fmt(v):
    if v is None:
        return "-"
    return f"{v:.4g}" if isinstance(v, float) else str(v)


def main(argv):
    table = "--table" in argv
    argv = [a for a in argv if a != "--table"]
    if len(argv) < 4:
        print(__doc__)
        return 2
    ref, ref2 = measure(load(argv[1])), measure(load(argv[2]))
    bad = 0
    if table:
        cols = ["fps", "dt_min", "dt_max", "dt_zero_frames"] + [c[0] for c in CHECKS] + \
               ["countdown_game_ms", "air_count", "jump_air_ms_max", "turbo_spans", "respawns", "item_respawns",
                "item_respawn_game_ratio", "item_box_respawns", "item_box_hidden_game_ms", "item_lifetimes", "item_life_game_ratio", "cpu_count", "cpu_air_count"]
        print("run\t" + "\t".join(cols))
        for path in argv[1:]:
            run = measure(load(path))
            print(path + "\t" + "\t".join(fmt(run.get(c)) for c in cols))
    for path in argv[3:]:
        run = measure(load(path))
        print(f"== {path}: {run.get('fps', 0):.1f} fps, dt {run.get('dt_min')}..{run.get('dt_max')} ms, "
              f"{run.get('dt_zero_frames')} zero-ms frames")
        for name, c, a, tol, verdict in compare(ref, ref2, run):
            print(f"  {verdict:7} {name:24} run {fmt(c):>10}  ref {fmt(a):>10}  {tol}")
            bad += verdict == "FAIL"
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
