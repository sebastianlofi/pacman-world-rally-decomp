# Frame-rate integration test (developer builds, needs the player's game data)

Checks that game logic stays sane when the enhanced build runs at frame rates other than 60: the same
scenario is run at several `[Display] FrameCap` values with `VSync = 0`, and every run is compared with a
60 fps reference. Outside ctest: it needs a developer build (`-DPMR_ENH_DEVELOPER=ON`, hook set 20
`dev-probe` in the game objects) and the player's own game data.

- `fps_drive.txt`: the input script (`PMR_ENH_INPUT_SCRIPT`): hold accelerate, timed steers, one hop /
  powerslide, two item uses, a capture at the end. Course: `-file RH_l1` (Rolling Hills, no jump).
- Probe: `PMR_ENH_PROBE=<file>` (game/Probe.h) writes one line per 250 ms of game time: wall ms, game ms,
  frames, `g_iDeltaTimeMS` min / max / mean, zero-ms frames, and for every kart its race position, laps,
  race time (code variables 0x7DA / 0x7D9 / 0x7DD), position and speed (kart Thing +0x90 / +0xB0), turbo,
  item, powerslide level, animation state; `NONFINITE` marks a NaN / inf value.
- Seed: `PMR_ENH_SEED=<n>` replaces the `srand(time(0))` of RandomNumberGenerator_Init (0x0049D4A0, run by
  the game's start-up after WinMain's own `srand(time(0))`, so it decides every later `rand()`).
- `run_fps.sh OUTDIR [CAPS...]` with `RUN_ONE` = the command that starts one run (it gets `FRAMECAP`,
  `VSYNC=0`, `SEED`, `PROBE=1`, `SCRIPT` in its environment) and `PROBE_OUT` = where that run leaves the
  probe log. Default caps `60 60 30 120 144 240 0 20 10`: the two 60 fps runs give the run-to-run noise.
- `fps_compare.py REF REF2 RUN...`: per run the measured rate and pass / fail per check: race timer against
  the wall clock and game time (0.5 %), countdown length, distance and speed at race time 10 / 30 / 60 s,
  top speed and the time to reach 95 % of it, turbo time, the player's race position and the CPU karts'
  laps at 60 s, stuck CPU karts (moved < 1 unit in 10 s), non-finite values. Tolerances: the larger of a
  fixed floor and three times the difference between the two 60 fps runs.

Not measured by the probe (would need more probe fields): jump air time (Rolling Hills has none), item /
power-up effect durations, item-box respawn, respawn after a fall, HUD animation and particle lifetimes.
