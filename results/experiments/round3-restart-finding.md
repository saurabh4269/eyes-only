# Round 3 finding: a restarted detector said OK to a drowsy driver

Found by the round-3 combined-fault tests (2026-12-15, full suite, all three images), before the fix.
The harness killed visiond while the mock driver's eyes were closed (DROWSY). slm restarted it; the new
detector learned its eyes-open baseline from closed eyes and reported OK. The warnd check failed as a
consequence (the status was already OK before warnd was killed).

```
 ADV drowsy_before_visiond_kill PASS (DMS DROWSY)
 ADV visiond_killed_mid_warning PASS (DMS UNAVAILABLE)
 ADV drowsy_again_after_visiond_restart FAIL (got 'DMS OK', want 'DMS DROWSY')
 ADV drowsy_again_after_warnd_restart FAIL (got 'DMS OK', want 'DMS DROWSY')
 ADV drowsy_before_visiond_kill PASS (DMS DROWSY)
 ADV visiond_killed_mid_warning PASS (DMS UNAVAILABLE)
 ADV drowsy_again_after_visiond_restart FAIL (got 'DMS OK', want 'DMS DROWSY')
 ADV drowsy_again_after_warnd_restart FAIL (got 'DMS OK', want 'DMS DROWSY')
 ADV drowsy_before_visiond_kill PASS (DMS DROWSY)
 ADV visiond_killed_mid_warning PASS (DMS UNAVAILABLE)
 ADV drowsy_again_after_visiond_restart FAIL (got 'DMS OK', want 'DMS DROWSY')
 ADV drowsy_again_after_warnd_restart FAIL (got 'DMS OK', want 'DMS DROWSY')
```

Secure log, around the restart:

```
ADV drowsy_before_visiond_kill PASS (DMS DROWSY)
slm: Component 'visiond' (pid 1376268) terminated by uncaught signal 9
warnd: CLUSTER UNAVAILABLE episode=36 (vision silent)
IVI| now playing "Highway Song" | banner: DMS UNAVAILABLE
ADV visiond_killed_mid_warning PASS (DMS UNAVAILABLE)
IVI| now playing "Highway Song" | banner: DMS UNAVAILABLE
warnd: CLUSTER OK episode=36
IVI| now playing "Highway Song" | banner: DMS OK
IVI| now playing "Highway Song" | banner: DMS OK
ADV drowsy_again_after_visiond_restart FAIL (got 'DMS OK', want 'DMS DROWSY')
```

Host reproduction (new clip `start_with_eyes_closed`, label written before the run), before the fix:

```
  start_with_eyes_closed seed 1 FAILED:
    expectation 0 failed (never OK in [0.0,6.0])
    timeline: 0.0:UNAVAILABLE 1.4:OK
CLIP start_with_eyes_closed 0/25
```

Fix (`src/vision/detect.c`, `DET_CALIB_MIN_DARK`): the baseline is accepted only if the eye band looks
open. Until then the detector stays UNAVAILABLE ("calibrating"), so a restart during drowsiness shows
MONITOR UNAVAILABLE, never OK. After the fix the clip passes 25/25 (host-test) and the in-guest checks are in
`results/SUMMARY.md` (`restarted_visiond_not_ok_while_closed`, `visiond_calibrates_when_eyes_open`).
