#!/usr/bin/env python3
"""Word start/end times per VO clip, from the take's character alignment (cached by el.py).
usage: words.py TAKE_DIR  -> TAKE_DIR/words.json  {id: [[word, start, end], ...]} relative to the clip file."""
import json, os, re, sys, glob
d = sys.argv[1]
meta = json.load(open(os.path.join(d, "lines.json")))
cache = os.path.join(os.path.dirname(__file__), "../../../../../shared/video/voice/cache/take")
joined = "\n".join(l["text"] for l in meta["lines"])
R = None
for sp in glob.glob(os.path.join(cache, "*.spec.json")):
    s = json.load(open(sp))
    if s.get("text") == joined and s.get("voice") == meta["voice_id"] and s.get("seed") == meta["seed"] and s.get("settings") == meta["settings"]:
        R = json.load(open(sp[:-len(".spec.json")] + ".take.json")); break
if R is None: sys.exit("take not found in cache")
al = R["alignment"]; ch = al["characters"]; st = al["character_start_times_seconds"]; en = al["character_end_times_seconds"]
S = "".join(ch)
out = {}; pos = 0
for l in meta["lines"]:
    i = S.find(l["text"], pos); assert i >= 0, l["id"]; pos = i + len(l["text"])
    words = []
    for m in re.finditer(r"\[[^\]]*\]|[^\s\[\]]+", l["text"]):
        a, b = i + m.start(), i + m.end() - 1
        words.append([m.group(), round(st[a] - l["take_start"], 3), round(en[b] - l["take_start"], 3)])
    out[l["id"]] = words
json.dump(out, open(os.path.join(d, "words.json"), "w"), indent=0)
for k, v in out.items(): print(k, " ".join(f"{w}@{s:.2f}" for w, s, e in v))
