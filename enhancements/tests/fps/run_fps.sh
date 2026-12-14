#!/bin/bash
# Frame-rate integration test runner (tests/fps/README.md). Runs the same scenario at several frame caps and
# compares every run with the 60 fps reference:
#   RUN_ONE='<command that starts one run>' run_fps.sh OUTDIR [CAPS...]
# RUN_ONE is called with FRAMECAP=<cap> VSYNC=0 SEED=<seed> PROBE=1 SCRIPT=<drive script> COURSE=<-file argument>
# MINFRAME_US=<us or empty> in its environment and must leave the probe log (PMR_ENH_PROBE) in $PROBE_OUT.
# COURSES (default "RH_l1:fps_drive.txt") is a list of course:script pairs; each course gets its own two 60 fps
# references (the first two caps). A cap written 0z is "Off" with PMR_ENH_MIN_FRAME_US=0 (0 ms frames allowed).
# Default caps: 60 60 30 120 144 240 0 0z.
set -u
OUT="$1"; shift
CAPS="${*:-60 60 30 120 144 240 0 0z}"
COURSES="${COURSES:-RH_l1:fps_drive.txt}"
HERE="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$OUT"
for cs in $COURSES; do
  course="${cs%%:*}"; script="${cs#*:}"
  i=0
  for cap in $CAPS; do
    i=$((i + 1))
    name="${course}-${i}-cap${cap}"
    minframe=""; fc="$cap"
    [ "$cap" = 0z ] && { fc=0; minframe=0; }
    echo "== $course run $i: FrameCap $cap"
    FRAMECAP=$fc MINFRAME_US=$minframe VSYNC=0 SEED=${SEED:-12345} PROBE=1 SCRIPT=$script COURSE=$course \
      bash -c "$RUN_ONE" > "$OUT/$name.log" 2>&1
    cp "$PROBE_OUT" "$OUT/$name.txt" 2>/dev/null || echo "   no probe log"
  done
  # file names relative to OUT (OUT may contain spaces); runs in run order (the number after the course)
  runs=()
  while IFS= read -r f; do runs+=("$f"); done < <(cd "$OUT" && ls "${course}"-*-cap*.txt | sort -t- -k2 -n)
  (cd "$OUT" && python3 "$HERE/fps_compare.py" --table "${runs[@]}") > "$OUT/${course}_compare.txt"
  grep -E "^==|FAIL" "$OUT/${course}_compare.txt"
done
