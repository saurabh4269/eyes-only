# Eyes Only: film look (built from ui/v2)

The film is the dashboard. Every frame is either the real ui/v2 cluster or a film element made from
the same parts: the same dark glass, metal rim, Manrope headline type, mono process text and
amber/red/green signal colours. There are no word-card slides, no generic wipes and no stock
lower-third templates. Rule from ui/v2/DESIGN.md: *"Each signal also has a word and an icon or
count. No speed, range or invented driving data fills the empty space."* The film keeps that rule:
no fake speedometers, clocks or trip data.

## 1. Tokens to import (copy, don't approximate)

From `ui/v2/cluster.css` (put these into one Remotion `theme.ts`):

| token | value | source |
|---|---|---|
| page background | `#050608` | cluster.css:5 |
| stage background | `radial-gradient(ellipse 80% 57% at 44% 17%,#252930 0%,#111418 56%,transparent 99%),#080a0d` | cluster.css:11 |
| text | `#f6f7fa` | cluster.css:6 |
| secondary text | `#d2d6dd` (reason lines), `#dde1e7` (header disclosure), `#d4d7de` (rails) | cluster.css:121, 25, 69 |
| accent: neutral / OK | `--accent: 224,229,238` | cluster.css:13 |
| accent: amber (DROWSY, UNAVAILABLE) | `255,175,52` | cluster.css:15 |
| accent: red (DISTRACTED) | `255,74,58` | cluster.css:16 |
| policy off | `#ff887a` | cluster.css:76 |
| leaked tile | bg `#ff5a4a24`, border `#ff796b`, text `#ff8b7e` | cluster.css:112, 115 |
| blocked tile | bg `#38d98a1f`, border `#5fe3a1`, text `#7ef0b6` | cluster.css:113, 116 |
| counter colours | leak `#ff796b`, none `#7ef0b6` | cluster.css:117-118 |
| easing | `--ease: cubic-bezier(.2,.75,.18,1)` | cluster.css:12 |
| bezel rim | `linear-gradient(115deg,#51555b,#c3c6ca 7%,#6d7177 15%,#33383f 30%,#171a1f 56%,#383c43 79%,#93989f 92%,#31343a)`, radius 60px, padding 3px, shadow stack at cluster.css:31 | cluster.css:28-32 |
| bezel inner | `linear-gradient(173deg,#24272c,#090b0e 25%,#020305 72%,#15181c)`, radius 57px | cluster.css:33-37 |
| glass | inset 17px, radius 44px, `box-shadow:0 0 0 1px #52565c7a,0 2px 4px #000`, sheen `linear-gradient(128deg,#fff1,transparent 15%,…)` | cluster.css:38-46 |
| amber glow layer | `.light` gradients with `rgba(var(--accent),…)` + `mix-blend-mode:color` | cluster.css:50-61 |

**Fonts** (local, OFL; ship them in the Remotion `public/`):
- `ui/v2/assets/manrope.woff2` as `Manrope`, weight 200–800 (cluster.css:2). Used for all titles,
  headlines and reason lines.
- `ui/v2/assets/mono.woff2` as `Mono` (JetBrains Mono), weight 100–800 (cluster.css:3). Used for
  process names, log lines, the status chip and the repo URL.
- Licences sit beside them (`manrope-LICENSE.txt`, `mono-LICENSE.txt`). No other fonts. In
  particular, don't use the old `film/terminal.html`'s SF Mono/Menlo.

**Icons:** `ui/v2/assets/icons.js` (Lucide, ISC). It exposes a global `lucide[name]` SVG string. Use
`eye` (brand), `coffee`, `video-off`, `shield-check`, `shield-off`, `power`, `monitor-off`,
`scan-eye`, `activity`, stroke-width 1.75 (1.5 for big symbols, cluster.css:18-19).

**Type scale** (keep it; it's what the UI already uses at 1920×1080):

| role | spec | source |
|---|---|---|
| brand wordmark | Manrope 750, 24px, uppercase, letter-spacing .23em; icon 57px | cluster.css:23-24 |
| rail label | Manrope 700, 19px, uppercase, .16em, `#d4d7de`; icons 28px | cluster.css:67-73 |
| alert title | Manrope 730, 91px, .054em, `rgb(var(--accent))`, glow `0 0 60px rgba(var(--accent),.22)` | cluster.css:82-83 |
| narration headline | Manrope 630, 69px, line-height 1.15, -.042em | cluster.css:120 |
| reason line | Manrope 30px, `#d2d6dd`, -.008em | cluster.css:121 |
| tile text | Mono 600, 17px, .02em | cluster.css:114 |
| big counter | Manrope 560, 123px, tabular-nums | cluster.css:124 |

## 2. Frame and safe area

All cluster shots are the full 1920×1080 ui/v2 stage: header, bezel, narration band. The stage's
built-in padding is 78px (cluster.css:10). Never zoom or crop the cluster (the user's rule: "zoom
must never crop the screen"). Movement comes only from the UI's own animations and from the
amber `.light` layer.

The header strip "QNX 8.0 · QEMU · simulated camera & infotainment" (index.html:17) stays on every
cluster shot and on the end card. It's part of the UI, not a disclaimer overlay (VIDEO-PLAN allows it).

## 3. Lower-thirds: the "rail chip"

There are only two lower-thirds in the film (S06 law, S07 Reuters) plus the S14 status chips. All
are built from the **rail** component (`index.html:25-28`, cluster.css:67-75), not a template.

- **Placement:** on the narration band (y ≈ 830–990), right-aligned in the empty space opposite the
  UI's headline (x from 1180 to 1842). That's the space the `#counter` column uses in audit scenes
  (cluster.css:122), so it never covers the UI's own text.
- **Style:** a 1px left border `#34383e` (the `#counter` divider, cluster.css:122). Rail text in
  Manrope 700 19px uppercase .16em `#d4d7de` for the label (`EU 2019/2144 · ADDW`), then a second
  line in Manrope 500 26px `#dde1e7` sentence case (`New registrations from 7 July 2026`). The S07
  chip has the label `SOURCE` and the line `Reuters · 6 Apr 2023`.
- **Status chip (S14):** the same divider. Label `/dev/dms/status` in **Mono** 500 19px `#959ca7`,
  then the word in Mono 600 64px, coloured by its accent: `OK` `rgb(224,229,238)`, `DROWSY` and
  `UNAVAILABLE` `rgb(255,175,52)`, `DISTRACTED` `rgb(255,74,58)`, with the same text-shadow as the
  alert title. This is the one place the film shows the raw status word next to the cluster's
  friendly title (MONITOR ACTIVE ↔ `OK`).
- **Motion in:** the UI's own `@keyframes enter` (`from {opacity:.12; transform:translateY(9px)}`,
  cluster.css:138) over .38s `var(--ease)`. Out: opacity to 0 over .25s.

## 4. `<RootShell>`: root's terminal in the same glass

S11 and S13 show infotainment root's console. They reuse the **bezel + glass** (cluster.css:28-46) at
the same size and position as the cluster (top 111px, height 641px), so the cut from cluster to
terminal feels like the screen behind the glass switching.

- **Rail inside the glass:** left `INFOTAINMENT · ROOT SHELL` with the `scan-eye` icon (the audit icon
  the UI already uses, cluster.js:170). Right: the policy indicator copied from `#policy`
  (shield-off and `Security policy off` in `#ff887a` for S11; shield-check and `Security policy on`
  in `#c3c8d0` for S13), cluster.css:74-76.
- **Body:** background `#07090c` (`.monitor`, cluster.css:48) with the faint `linear-gradient(145deg,
  #20242b,#090b10 80%)` of `#audit` (cluster.css:108). Text in **Mono** 500 22px, line-height 1.3,
  bottom-anchored and scrolling up (as `film/terminal.html` does).
- **Line colours**, mapped from the old `terminal.html` classes (film/terminal.html:12-13) onto
  ui/v2 tokens:

  | line kind (regex from terminal.html:19-28) | colour |
  |---|---|
  | `HARNESS…`, `PEEK…`, `warnd…`, `X …` (dim) | `#959ca7` (the `#dead` grey, cluster.css:101) |
  | ` LEAKED` | `#ff8b7e` |
  | ` TAMPERED` | `rgb(255,175,52)` (amber) |
  | ` DENIED` | `#7ef0b6` |
  | face rows `^\s+[|+]` | `#f6f7fa` at 600 weight, with a faint glow `0 0 18px #ffffff22` |
  | anything else (`/proc/boot/ksh: …`) | `#d2d6dd` |

- **Content:** `film/v2/terminal/naive.txt` and `secure.txt`, generated verbatim by `sed` (SCRIPT.md
  pre-flight). The component only reveals lines; it never edits them.
- **Narration band under the bezel** stays: in S11 it shows the UI's headline style with **"Root
  saw the driver."** carried over from S10; in S13 **"Root got zero frames."** carried from S12.
  Same text and position as the cluster, so the band doesn't jump on the cut.

## 5. Transitions (only three kinds)

1. **Hard cut** is the default between stills and recordings. Cut on the frame where the next
   state is already settled (after the UI's own `enter` animation).
2. **Power-down collapse** (cluster → terminal, S10→S11, and back in S12): reuse the UI's own
   `@keyframes cut` (`55% {opacity:.76; transform:scaleY(.018)} 100% {opacity:0; transform:scale(.04,
   .002)}`, .28s) and the `.shutter` line `@keyframes fall` (`linear-gradient(transparent 49%,
   #cdd5e3 50%,transparent 51%)`, .39s), cluster.css:107, 130-131, 136-137. Apply them to the glass
   contents (not the bezel), then fade the terminal in with `@keyframes fade` .7s (cluster.css:139).
   It's the same move the viewer saw when the music died in the cold open, so it reads as "the
   screen switched".
3. **Amber illuminate** for warnings (S03, S05, S16): `@keyframes illuminate` (`from {opacity:.1}`,
   .85s, cluster.css:135) on the `.light` layer. This is the UI's own animation in the recordings,
   and the film adds no other.

No cross-dissolves between cluster states: the cluster switches in steps, and dissolving it would
lie about how it works.

## 6. End card (S17)

The stage, the header strip and the **empty bezel** are drawn exactly as in index.html. The glass is
dark: `#020305` with the road artwork (`ui/v2/assets/road.png`) at 25% opacity behind the neutral
`.light`.

- Centred in the glass: the `eye` icon at 94px (the `#symbol` size, cluster.css:81) above **EYES
  ONLY** in the alert-title style (Manrope 730, 91px, .054em, neutral accent `#fafbff` per
  cluster.css:86). It fades in with `illuminate`.
- Narration band: headline **"Can warn. Can't spy."** in the h2 style (69px, 630, -.042em). Reason
  line in the `p` style: `github.com/saurabh4269/eyes-only`, set in Mono 26px `#d2d6dd` (check that
  the repo is public before upload).
- No logos, partner marks or tool credits.

## 7. Colour script (what the eye sees across the film)

| time | dominant light | why |
|---|---|---|
| 0:00–0:07 | neutral silver | calm, music on |
| 0:07–0:22 | **amber** | the warning that survived, the tired driver |
| 0:22–0:31 | silver | the law, the camera |
| 0:31–0:39 | **red** (distracted) | unease: cameras and secrets |
| 0:44–1:08 | **red leak tiles**, amber UNAVAILABLE, then the white face on near-black | the twist |
| 1:08–1:26 | **green** BLOCKED / DENIED | the flip |
| 1:26–1:34 | silver → amber → red → amber, one per word | the insight |
| 1:34–1:48 | amber | never silent, take a break |
| 1:48–1:55 | silver, dark glass | home |

## 8. Accessibility

- An SRT of the VO ships with the upload. No burned-in subtitles over the cluster (CAPTURE.md).
- Every signal stays readable with the sound off. The UI's headline band carries the story by itself
  (DESIGN.md: "the sequence clear even with the sound off").
