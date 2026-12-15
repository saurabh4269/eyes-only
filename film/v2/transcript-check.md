# Eyes Only: transcript check

Film: `film/v2/eyes-only.mp4` (render r4, 103.73 s). Voice: ElevenLabs eleven_v3, one take (seed 11) split per line,
then atempo 1.06. v09 was re-voiced for r4 with the same voice and settings (`voice/take-v09b`, see AUDIT.md). Speech-to-text: ElevenLabs STT via `shared/video/voice/el.py`.

## 1. Every clip, on its own (`voice/final/check.md`)

| | id | match | script | heard |
|---|---|---|---|---|
| ok | v01a | 0.93 | Evening, night owls. This one's for everyone still | Evening, night owls. This one's for everyone |
| ok | v01b | 1.00 | driving tonight. | driving tonight. |
| ok | v02 | 1.00 | [clears throat] Sorry about that. Lost you for a sec. | [clears throat] Sorry about that. Lost you for a sec. |
| ok | v03 | 1.00 | [exhales] It's late. And your eyes are doing the slow-blink thing. | It's late, and your eyes are doing the slow blink thing. |
| ok | v04 | 0.91 | Since July twenty twenty-six, every new car in the EU must catch you looking away. So, a camera on your face. All night. | Since July 2026, every new car in the EU must catch you looking away. So, a camera on your face all night. |
| ok | v05 | 0.88 | Car cameras? [sighs] Not great at secrets. Reuters, twenty twenty-three: carmaker staff sharing clips from customers' cars. | Car cameras? [sighs] Not great at secrets. Reuters, 2023. Carmaker staff sharing clips from customers' cars. |
| ok | v06 | 1.00 | And this camera shares a computer with your music. [coughs] And the apps. And the internet. | And this camera shares a computer with your music [clears throat], and the apps, and the internet. |
| ok | v07 | 1.00 | Late-night question. No security policy. Somebody hacks the music player, gets root. What can they see? | Late night question. No security policy. Somebody hacks the music player, gets root. What can they see? |
| ok | v08 | 1.00 | Oh. Oh, that's... not great. | Oh. Oh, that's not great. |
| ok | v09 | 1.00 | Seven tries. Seven times, it got in. | Seven tries. Seven times it got in. |
| ok | v10 | 1.00 | [whispers] That's you. | That's you. |
| ok | v11 | 1.00 | Not your best angle. | Not your best angle. |
| ok | v12 | 1.00 | Same programs. Same attacks. One change: the QNX security policy is on. | Same programs, same attacks, one change. The QNX security policy is on. |
| ok | v13 | 1.00 | Zero. | zero. |
| ok | v14 | 0.91 | Operation not permitted. [laughs softly] Best three words in computing. Twenty times, no. | Operation not permitted. [chuckles] Best three words in computing. 20 times no. |
| ok | v15 | 1.00 | From outside the camera, four words are all anyone can read. Okay. Drowsy. Distracted. Unavailable. | From outside the camera, four words are all anyone can read. Okay. Drowsy, distracted, unavailable. |
| ok | v16 | 1.00 | Can't see you? It says so. Even with the camera and the radio both down. | Can't see you? It says so, even with the camera and the radio both down. |
| ok | v17 | 1.00 | So do what the coffee cup says. Pull over. Your face stays in the car. | So do what the coffee cup says. Pull over. Your face stays in the car. |
| ok | v18 | 1.00 | This has been the late shift. [softly] Drive safe. | This has been the late shift. Drive safe. |

0 flagged of 19.

Edits to the take (all in `tools/build.py`):
- v09 (r4): re-voiced as "Seven tries. Seven times, it got in." (6 of the 7 LEAKED results read a frame, so "got your face" overstated it). No trim needed; it transcribes 1.00.
- v14: "Twenty tries." is cut out (5.42–6.68 s of the clip). The log has 20 refusals, but the tries include an allowed
  positive-control read and a shared-memory scan that found nothing, so "tries" overstated it. The line now ends "Twenty times, no."
- v01 is two clips on purpose: the radio host is cut off at "still dri—" when the music app is killed (scripted gag).

## 2. The finished mix (music, SFX and voice together)

`qc/final-mix-stt.txt`, STT of the film's own audio track:

> Evening, night owls. This one's for everyone still dri- [clears throat] Sorry about that. Lost you for a sec. It's late, and your eyes are doing the slow blink thing. Since July 2026, every new car in the EU must catch you looking away. So, a camera on your face all night. Car cameras, [sighs] not great at secrets. Reuters 2023, carmaker staff sharing clips from customers' cars, and this camera shares a computer with your music, [clears throat] and the apps, and the internet. Late-night question, no security policy. Somebody hacks the music player, gets root. What can they see? Oh, oh, that's not great. Seven tries. Seven times it got in. [keyboard clacking] That's you. Not your best angle. Same programs, same attacks. One change, the QNX security policy is on. Zero. Operation not permitted. [chuckles] Best three words in computing. 20 times no. From outside the camera, four words are all anyone can read. Okay, drowsy, distracted, unavailable. Can't see you? It says so, even with the camera and the radio both down. So do what the coffee cup says, pull over. Your face stays in the car. This has been the late shift. Drive safe.

Every scripted word comes back through the music, including the whispered "That's you." and the radio-EQ'd lines.
"[keyboard clacking]" and "[beep]" are the film's own keyclick and buzzer SFX. Burned-in subtitles: none; a sidecar
`eyes-only.srt` is generated from the same timings.

Not yet listened to end to end by a human.
