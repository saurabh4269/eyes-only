# Detector branch list (`src/vision/detect.c`)

Measured with clang `--coverage` on `tests/clips.c` (`make host-test` set, 25 faces per clip):
**100% of lines and branches executed; 92.4% of branch outcomes taken (122 of 132).** Reproduce:

```sh
cc -O0 --coverage -o /tmp/clips tests/clips.c src/vision/detect.c src/common/scene.c -lm && /tmp/clips 25
xcrun llvm-cov gcov -b clips-detect.gcda     # or: gcov -b detect.c (GCC)
```

| Decision | Covered by | Outcome never taken, and why |
|---|---|---|
| live image: too dark / too bright / flat | `lens_covered`, `glare`, `flat_grey` | — |
| frozen: same bytes with a new sequence number; new bytes with the same number | `frozen_feed`, `replayed_bytes`, `stuck_counter` | — |
| frame missing | `frames_stop`, `frames_stop_10s` | — |
| calibration: no face yet; eyes not open; accepted | `empty_seat_first`, `start_with_eyes_closed`, every clip | — |
| face found: region bounds, area 5–70%, contrast ≥ 40 levels, width 15–85%, height 20–95% | `no_face_4s`, `low_contrast` (contrast), every clip | **face too small, too large or touching the frame edge** (7 outcomes): the synthetic renderer never draws such faces. Check on the board: sit far back, lean in close, lean out of frame (HARDWARE-BRINGUP.md step 9). |
| away: off-centre or no face; back after `DET_BACK_RUN` | `look_away_4s`, `glance_1s`, `away_right_after_calibration` | — |
| PERCLOS: window not yet full; ≥ 60% → DROWSY; ≤ 30% → clear | `eyes_closed`, `slow_blinks`, `recover_after_drowsy`, `closed_1s` | — |
| defensive guards | — | `fc == 0` (a face with no bright pixel), an empty Otsu class, and `why` already set while calibrating (3 outcomes): unreachable with a found face; kept as guards |

Labels are written before a clip first runs. One label was corrected after its first run
(`low_contrast`, round 4): it demanded "never OK" from the first dim frame, which contradicts the
designed 2 s glance tolerance (`glance_1s`); the corrected label is "no OK once the tolerance has
passed". The comment in `tests/clips.c` says so.
