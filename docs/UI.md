# The driver-facing cluster

**Current design: [`ui/v2/`](../ui/v2/)** (stills in `ui/v2/screenshots/`, capture guide in
[`ui/v2/CAPTURE.md`](../ui/v2/CAPTURE.md)). The first design, below, is kept for the film, which was made with it.

The style is "a real car cluster":
- a dark, calm screen with big tell-tales;
- the usual cluster colour code: red for danger, amber for warning, green or white for information;
- one warning at a time;
- a solid "camera data stays in car" ring;
- an infotainment tile that greys out while the warning still shows.

These screenshots come from the **QEMU x86_64** run in `results/`. `host/cluster.html` replays
the guest's own warnd output (`results/*-events.jsonl`): the lines warnd writes to the guest's
cluster serial port. The camera is the mock camera. Infotainment is a stand-in program. To
regenerate after `tests/run-all.sh`:

```sh
python3 film/make-assets.py --ui docs/screenshots
```

| State | Screenshot |
|---|---|
| OK: green eye, "DRIVER MONITOR ACTIVE" | ![ok](screenshots/cluster-ok.png) |
| DROWSY: amber cup | ![drowsy](screenshots/cluster-drowsy.png) |
| DISTRACTED: red "EYES ON ROAD" | ![distracted](screenshots/cluster-distracted-eyes-on-road.png) |
| UNAVAILABLE: amber crossed camera (lens covered) | ![unavailable](screenshots/cluster-unavailable.png) |
| Infotainment killed (`kill -9`): tile grey, chip **INFOTAINMENT: DEAD** | ![ivi stopped](screenshots/cluster-infotainment-stopped.png) |
| A new DROWSY warning while infotainment is still dead | ![drowsy, ivi stopped](screenshots/cluster-drowsy-infotainment-stopped.png) |
| End of the run with the QNX policy: ring solid green; counts of attempts refused and succeeded | ![ring, policy](screenshots/cluster-ring-policy.png) |
| End of the run without a policy: ring dashed red, "NOT confined" | ![ring, no policy](screenshots/cluster-ring-no-policy.png) |

What the counter means: the bottom line counts the attempts in the attack run that tried to
reach the camera (`ATTACK`, `SHELL` and `EXFIL` lines), refused against succeeded. The positive
control and the confirmation scans are not counted. Round-2 `ADV` tests are reported in
`results/SUMMARY.md` and are not part of this counter. No timing numbers appear on screen.

**On the Pi**, warnd draws the same cluster itself with QNX Screen, from `src/warn/cluster_draw.c`.
Host renders of that code are in `ui/screenshots/pi-screen-*.png` (`make host-test` checks their
pixels). The Pi version has no infotainment chip on purpose, because warnd must not depend on
infotainment in any way. It has not been seen on a real display yet.
