# Eyes Only · capture guide

Run these commands from the Eyes Only repository root. Open `ui/v2/index.html` directly to see the new warning with infotainment offline. The local page needs no network, build or package install. The artwork, fonts, icons and recording travel with the directory.

## Stills

Python 3 and a Chromium browser are sufficient. If auto-detection fails, set `CHROME` to the browser executable. Each command replaces the corresponding 1920 × 1080 PNG in `ui/v2/screenshots/`. Use `python3 ui/v2/capture.py all` to capture the whole set.

| Film moment | Command |
| --- | --- |
| Monitor active | `python3 ui/v2/capture.py calm` |
| Eyes closed | `python3 ui/v2/capture.py drowsy` |
| Looking away | `python3 ui/v2/capture.py distracted` |
| Music playing before termination | `python3 ui/v2/capture.py before` |
| Infotainment stopped, monitor still OK | `python3 ui/v2/capture.py offline` |
| New drowsiness warning while stopped | `python3 ui/v2/capture.py independent` |
| Music player restarted | `python3 ui/v2/capture.py restarted` |
| Lens covered | `python3 ui/v2/capture.py unavailable` |
| Infotainment root, policy off | `python3 ui/v2/capture.py naive` |
| Infotainment root, policy on | `python3 ui/v2/capture.py secure` |
| Camera and infotainment both stopped | `python3 ui/v2/capture.py combined` |

To hold any still in a browser, append `?scene=independent` to the HTML file URL, substituting the last word of the command. The film band and simulation disclosure are baked into the layout. Frame the full 16∶9 viewport and omit any extra caption overlay.

## Motion and live input

Append one of these queries to the HTML file URL. Reload to replay. The cuts use editorial holds between real events. The page respects the viewer’s reduced motion setting.

- `?play=kill` plays the shutdown, the new alert and the restart in order.
- `?play=naive` and `?play=secure` step through each attack result. Cut between their final holds to compare the same root user with the policy off and on.

For a growing run, use `python3 ui/v2/capture.py --follow results/secure-events.jsonl` and open `http://127.0.0.1:5572/`. Stop with Ctrl-C. The helper runs the existing mirror from a disposable directory under v2. It serves this design instead of the original page. Use only one mirror on that port. Reload after a disconnect or a new boot.

When the repository is already served over HTTP, `ui/v2/index.html?replay=../../results/secure-events.jsonl` also accepts the original JSONL directly. The existing replay parameters `seek`, `stop`, `speed` and `still` work here.

## Recording and counts

The bundled excerpt comes from `results/secure-events.jsonl` and `results/naive-events.jsonl` at commit `a7442e9`. The extractor preserves event order, omits clock values and unrelated output, and keeps the fields needed for the display. Still selection uses test markers. The two attack stills stop at the boundary before the separate compromised-vision tests. At that point the unprotected run actually reports UNAVAILABLE.

- Recreate this sample and its stills with `python3 ui/v2/capture.py --refresh --ref a7442e9 all`.
- After both local runs finish, use `python3 ui/v2/capture.py --refresh all` to replace the sample and stills from those files.

**Leaks** counts the infotainment ATTACK or SHELL results marked LEAKED (the same scope as the
infotainment columns of `results/SUMMARY.md`: no status control, `read_drop`, `shmem_after_exfil`, EXFIL, LAB or
ADV). The seven tiles are the seven attacks on the frames (physical memory, camera device, vision memory, user
switch, two typed child processes, shell copy). Six of the seven LEAKED results read frame bytes; the user
switch (`setuid_vision`) opened visiond's memory, which holds the frame, without reading it. So the
counter says "Leaks", not "frames"; hover a tile for its name. A tile turns red for LEAKED and green
for DENIED (shown as BLOCKED).

**Copy rules** (shared/REDESIGN.md addendum): one headline of six words or fewer and at most one reason line
of ten words or fewer per scene, set in `story()` in `cluster.js`. In the run without a policy the monitor shows
UNAVAILABLE during the attacks because infotainment root kills the detector (`SHELL kill_visiond TAMPERED`);
the reason line says so.
