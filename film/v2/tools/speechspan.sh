#!/bin/bash
# Print, per clip: total duration, first and last non-silent time (-45 dB), and the net speech span.
tot=0
for f in "$@"; do
  d=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$f")
  read s e < <(ffmpeg -i "$f" -af silencedetect=n=-45dB:d=0.12 -f null - 2>&1 | python3 -c "
import sys,re
d=float('$d'); t=sys.stdin.read()
ss=[float(x) for x in re.findall(r'silence_start: ([\d.]+)',t)]; se=[float(x) for x in re.findall(r'silence_end: ([\d.]+)',t)]
start=0.0
if ss and ss[0]<0.01 and se: start=se[0]
end=d
if len(ss)>len(se): end=ss[-1]
elif ss and se and abs(se[-1]-d)<0.02: end=ss[-1]
print(round(start,3),round(end,3))")
  printf "%-10s %6.2f  %6.2f-%6.2f  net %5.2f\n" "$(basename $f .wav)" $d $s $e $(python3 -c "print($e-$s)")
done
