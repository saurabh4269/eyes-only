#!/bin/sh
# Start Closed Loop on a Raspberry Pi 5 running the QNX 8.0.5 Quick Start
# Target Image. Run as root (sudo) from the directory holding the aarch64le
# binaries. See HARDWARE-BRINGUP.md for the full procedure and checks.
#
#   run.sh [--camera mock|sensor] [--unit N] [--led PIN] [--buzzer PIN]
#          [--screen-gid GID] [--no-screen] [--policy secpol.bin] [--vision-verbose]
#
# SPDX-License-Identifier: Apache-2.0
DIR=$(cd "$(dirname "$0")" && pwd)
CAMERA=sensor UNIT=3 LED=16 BUZZER=20 SCREEN=1 POLICY= SGID= VISARGS='-r /dev/dms'
while [ $# -gt 0 ]; do
    case $1 in
    --camera) CAMERA=$2; shift;;
    --unit) UNIT=$2; shift;;
    --led) LED=$2; shift;;
    --buzzer) BUZZER=$2; shift;;
    --screen-gid) SGID=$2; shift;;
    --no-screen) SCREEN=0;;
    --policy) POLICY=$2; shift;;
    --vision-verbose) VISARGS='-r /dev/dms -v';;   # one 'visiond: face= dark=' line per second (numbers only, no image)
    *) echo "unknown option $1"; exit 2;;
    esac
    shift
done

[ "$(id -u)" = 0 ] || { echo "run as root (sudo)"; exit 1; }
for b in camd visiond warnd ivi; do [ -x "$DIR/$b" ] || { echo "missing $DIR/$b"; exit 1; }; done

# camd: the real camera needs the sensor service's group (521) at connect time.
if [ "$CAMERA" = sensor ]; then
    waitfor /dev/sensor/camera$UNIT 10 || { echo "no /dev/sensor/camera$UNIT: is the sensor service up?"; exit 1; }
    CAMARGS="-c sensor:$UNIT -U 101:521"
else
    CAMARGS="-r /dev/dms -U 101:101"
fi

# warnd: Screen cluster + LED/buzzer. Screen clients must be in group 'screen'.
if [ -z "$SGID" ]; then SGID=$(grep '^screen:' /etc/group | cut -d: -f3); fi
WARNARGS="-g $LED,$BUZZER"
if [ "$SCREEN" = 1 ]; then
    [ -n "$SGID" ] || { echo "no 'screen' group found; pass --screen-gid or --no-screen"; exit 1; }
    WARNARGS="-S $WARNARGS -U 103:$SGID"
else
    WARNARGS="$WARNARGS -U 103:103"
fi
[ -e /dev/gpio/msg ] || echo "warning: /dev/gpio/msg missing (rpi_gpio not running): LED/buzzer off"

TC= TW= TV= TI=
if [ -n "$POLICY" ]; then
    # A pushed policy is enforced from now on. Servers started BEFORE the push
    # (sensor, screen, rpi_gpio) keep untyped channels: see HARDWARE-BRINGUP.md step 7
    # for the custom image that types them too.
    secpolpush "$POLICY" || { echo "secpolpush failed"; exit 1; }
    TC='<SLM:type>cam_t</SLM:type>'; TW='<SLM:type>warn_t</SLM:type>'
    TV='<SLM:type>vision_t</SLM:type>'; TI='<SLM:type>ivi_t</SLM:type>'
fi

sed -e "s|@DIR@|$DIR|g" -e "s|@CAMARGS@|$CAMARGS|" -e "s|@WARNARGS@|$WARNARGS|" -e "s|@VISARGS@|$VISARGS|" \
    -e "s|@TYPE_CAM@|$TC|" -e "s|@TYPE_WARN@|$TW|" -e "s|@TYPE_VISION@|$TV|" -e "s|@TYPE_IVI@|$TI|" \
    "$DIR/slm-pi5.xml.in" > /tmp/closed-loop-slm.xml
echo "camd $CAMARGS"
echo "warnd $WARNARGS"
# own interface name: the QSTI may already run an slm on /dev/slm
slm -n /dev/slm-closed-loop -b 1 -R 60/min /tmp/closed-loop-slm.xml &
waitfor /dev/dms/status 10 && cat /dev/dms/status
