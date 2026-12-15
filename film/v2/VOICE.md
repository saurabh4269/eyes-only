# Eyes Only: voice

## The character: the Late Shift host

A late-night FM radio host, mid-40s, who's done the 1-to-5 slot for years and actually likes the
people who are still awake. He talks to one driver, not to an audience: close to the mic, low,
unhurried, a smile you can hear, and a habit of underplaying anything dramatic. He's funny the
dry way ("Not your best angle"), never the loud way. When something scary happens he gets
*quieter*, not louder.

He's also part of the plot. He lives in the car's radio, so when infotainment is killed, his voice
dies mid-word with the music. When slm brings the radio back, he clears his throat and carries on.
That's why he is radio-EQ'd at the start and the very end, and full-range close-mic in between
(SCRIPT.md S01, S04, S17).

**Why this voice for this film:** the person is alone in a car at night, and a late-night host is the
companion people actually have there. His calm makes the cold-open silence land, his whisper makes
the face land, and his dry humour keeps a privacy film from turning into a lecture. In the set of
five he's the only hushed, intimate voice: the others are a bubbly American game-show host (Nobody
Has To Die), a gravelly arcade announcer (Ghost in the Servo), a deadpan British safety inspector
(Permission Slip) and a soft, warm dad (Hold My Paw).

**Note for Hold My Paw's director:** both of us are soft male voices. Keep them apart. The Late
Shift host is lower (baritone), smoky, wry and North American FM. The dad should be lighter and
brighter, with a different accent if possible. If they still sound alike, Eyes Only switches to its
female fallback below.

## Requirements

| | |
|---|---|
| gender | male (fallback: female, see below) |
| age | 40–50 |
| accent | soft North American, "quiet-storm FM" (not newsreader, not movie-trailer) |
| pitch | low baritone, relaxed, a little smoke or grain, no vocal fry on every line end |
| energy | 3/10 baseline. Warmth 8/10. It rises a notch only for "Oh, that's… not great." |
| pace | slow, about 140–150 wpm inside lines, with real pauses. The script is timed for 2.5 words/s max |
| mic | close and intimate (proximity bass). Dry booth, no reverb from the voice itself |
| must be able to | whisper cleanly ("That's you."), laugh softly without breaking into a guffaw, clear his throat convincingly, deadpan |
| must avoid | hype, trailer gravel (that's Ghost in the Servo's announcer), British RP (that's Permission Slip), sing-song brightness (that's the game-show host) |

**eleven_v3 settings (starting point):**
- model `eleven_v3`, stability **Natural** (0.5). Go to **Creative** (0.0) only for v08/v10/v14 if
  the tags ([whispers], [laughs softly]) come back flat. Never use **Robust**: it flattens the tags.
- speed 0.95. similarity boost 0.75 (if the voice is a library voice). Speaker boost on.
- Generate each SCRIPT.md line (v01–v18) as its own clip. Cache by hash of text + settings + voice id.
  Generate 3 takes for v02, v08, v10, v11 and v14 (the character beats), and pick by ear.
- Post: radio EQ for v01, the first two words of v02, and v18: band-pass 300 Hz–3.4 kHz, light
  saturation, mono, −2 dB. Everything else stays full-range.

## Example lines (as they go to v3)

1. `[clears throat] Sorry about that. We, uh, lost you for a second.` (the comeback; tests the
   throat-clear and the "uh")
2. `[whispers] That's you.` … then a separate take: `Not your best angle.` (tests whisper and
   deadpan; the second must be dry, not jokey)
3. `Operation not permitted. [laughs softly] Best three words in computing.` (tests the soft laugh,
   which has to be warm and short)

## Candidates

`shared/video/voice/samples/` didn't exist when this was written (`shared/video/voice/` was still
empty on 2026-12-15), so these are **requirements only**, with no candidate voice IDs yet.

When the samples exist, audition with the three lines above and pick by:
1. the whisper is truly quiet and still intelligible;
2. the soft laugh sounds like a person, not a sample;
3. it doesn't sound like the Hold My Paw dad or the Ghost in the Servo announcer, played back to back.

Search terms for the ElevenLabs library if building the shortlist by hand: "late night radio",
"deep calm narrator", "smooth baritone", "intimate storyteller" (male, American, middle-aged).

**Female fallback** (use it if a male candidate collides with Hold My Paw): a low, smoky alto
late-night host, 40s, North American, with the same wryness and pace. The script needs no rewrite.
