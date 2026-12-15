#!/bin/bash
# Headless captures of the real ui/v2 for the Eyes Only film. Run from anywhere.
set -eo pipefail
ROOT="$(cd "$(dirname "$0")/../../../../.." && pwd)"   # qnx-global
cd "$ROOT"
P=projects/closed-loop/film/v2/remotion/public/eyes/shots
mkdir -p $P
cap() { node shared/video/capture/capture.mjs --root projects/closed-loop/ui/v2 --page index.html --format jpeg --quality 90 --quiet "$@"; }
what="${1:-all}"
if [ "$what" = all ] || [ "$what" = play ]; then
  cap --query "play=kill"   --duration 12.5 --out $P/A-kill
  cap --query "play=naive"  --duration 11.5 --out $P/B-naive
  cap --query "play=secure" --duration 12   --out $P/C-secure
  cap --query "play=tour"   --duration 12.5 --out $P/T-tour
fi
if [ "$what" = all ] || [ "$what" = stills ]; then
  for s in calm drowsy distracted unavailable combined; do
    cap --query "scene=$s&enter=1" --duration 1 --out $P/D-$s
  done
fi
if [ "$what" = all ] || [ "$what" = pages ]; then
  # Film-only pages (film/v2/pages): root's terminal inside the cluster glass, and the end card.
  pg() { node shared/video/capture/capture.mjs --root projects/closed-loop --format jpeg --quality 90 --quiet "$@"; }
  pg --page film/v2/pages/shell.html --query "log=naive"  --duration 5   --out $P/S-naive
  pg --page film/v2/pages/shell.html --query "log=secure" --duration 6.5 --out $P/S-secure
  pg --page film/v2/pages/endcard.html --duration 2.5 --out $P/E-card
fi
