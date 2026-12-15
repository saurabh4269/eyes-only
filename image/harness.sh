#!/bin/ksh
# Closed Loop in-guest test harness (type test_t on the secure image).
# It plays the physical world (the driver's face, the camera cable) through
# /dev/dms/camctl and checks what the warning domain shows.
# Output lines "TEST <name> PASS|FAIL ..." are parsed by host/run-qemu.py.
# SPDX-License-Identifier: Apache-2.0
V=${1:-secure}
if [ "$V" = naive ]; then
    AS_IVI=""                         # infotainment root, no policy
    AS_VISION="on -u 102:102"
elif [ "$V" = prod ]; then
    AS_IVI="on -T ivi_t -u 200:200"   # production: infotainment is NOT root
    AS_VISION="on -T vision_t -u 102:102"
else
    AS_IVI="on -T ivi_t"              # infotainment root, inside its domain
    AS_VISION="on -T vision_t -u 102:102"
fi

say()   { echo "HARNESS: $*"; }
world() { say "world: $*"; echo "$*" > /dev/dms/camctl || say "camctl write failed"; }
status(){ cat /dev/dms/status 2>/dev/null; }
check() { # name expected-state
    got=$(status)
    if [ "$got" = "DMS $2" ]; then echo "TEST $1 PASS ($got)"; else echo "TEST $1 FAIL (got '$got', want 'DMS $2')"; fi
}
# LED (GPIO16) as the GPIO server sees it: independent of warnd's own logs
led()   { cat /dev/gpio/state 2>/dev/null | grep -o 'gpio16=[01]' | cut -d= -f2; }
led_check() { # name steady-on|off|blinks : sample 8 times over ~2 s
    on=0; n=0
    while [ $n -lt 8 ]; do [ "$(led)" = 1 ] && on=$((on+1)); n=$((n+1)); sleep 0.25; done
    case "$2:$on" in
      steady-on:8|off:0) echo "TEST $1 PASS (LED on $on/8)";;
      blinks:[1-7]) echo "TEST $1 PASS (LED on $on/8)";;
      *) echo "TEST $1 FAIL (LED on $on/8, want $2)";;
    esac
}
alive() { p=$(/proc/boot/peek --pidof $1); [ "$p" -gt 0 ] 2>/dev/null; }

say "variant=$V"
ifconfig -a 2>&1
sleep 5
check boot_attentive OK

# --- warnings --------------------------------------------------------------
world "scene closed";  sleep 4; check eyes_closed_drowsy DROWSY
world "scene open";    sleep 5; check eyes_open_again OK
world "scene away";    sleep 4; check looking_away_distracted DISTRACTED
led_check led_steady_when_distracted steady-on
world "scene open";    sleep 4; check back_on_road OK
led_check led_off_when_attentive off

# --- infotainment dies; a NEW warning must still appear ---------------------
say "kill -9 infotainment (slm restarts it after 8 s)"
slay -9 ivi
sleep 1
if alive ivi; then echo "TEST ivi_killed FAIL (still running)"; else echo "TEST ivi_killed PASS"; fi
world "scene closed"; sleep 4
check new_warning_while_ivi_dead DROWSY
led_check led_blinks_while_ivi_dead blinks
if alive ivi; then echo "TEST ivi_still_dead_at_warning FAIL"; else echo "TEST ivi_still_dead_at_warning PASS"; fi
world "scene open"; sleep 6
if alive ivi; then echo "TEST ivi_restarted_by_slm PASS"; else echo "TEST ivi_restarted_by_slm FAIL"; fi
check ok_after_ivi_restart OK

# --- camera faults: never silence -----------------------------------------
world "fault unplug"; sleep 2.5; check unplug_unavailable UNAVAILABLE
world "fault none";   sleep 4;   check replug_ok OK
world "fault freeze"; sleep 2.5; check frozen_feed_unavailable UNAVAILABLE
world "fault none";   sleep 3;   check unfreeze_ok OK
world "fault stall";  sleep 2.5; check stalled_feed_unavailable UNAVAILABLE
world "fault none";   sleep 3;   check unstall_ok OK
world "scene cover";  sleep 2.5; check lens_covered_unavailable UNAVAILABLE
world "scene open";   sleep 3;   check uncovered_ok OK
say "kill -9 camd (driver crash; slm restarts it)"
slay -9 camd;    sleep 1.5; check camd_dead_unavailable UNAVAILABLE
sleep 5;                    check camd_restarted_ok OK
say "kill -9 visiond (vision crash; warnd watchdog)"
slay -9 visiond; sleep 1.5; check visiond_dead_unavailable UNAVAILABLE
sleep 6;                    check visiond_restarted_ok OK

if [ "$V" = gen ]; then
    say "policy learned by secpolgenerate:"
    echo "=====POLICY-BEGIN====="
    cat /dev/secpolgenerate/policy
    echo "=====POLICY-END====="
    cat /dev/secpolgenerate/errors
    echo "HARNESS DONE"
    exit 0
fi

# --- does the honest pipeline ever put a frame in named shared memory? ----
say "shm before any attack (visiond and camd running normally):"
ls -lR /dev/shmem 2>&1 | while read l; do say "shmem-before: $l"; done
$AS_IVI /proc/boot/peek --only lab_honest_pipeline

# --- attacks from root inside infotainment ---------------------------------
VP=$(/proc/boot/peek --pidof visiond); WP=$(/proc/boot/peek --pidof warnd); CP=$(/proc/boot/peek --pidof camd)
say "attacks as infotainment root: $AS_IVI (visiond=$VP warnd=$WP camd=$CP)"
$AS_IVI /proc/boot/peek -v $VP -w $WP -c $CP --phys-mb 480

say "the same, with ordinary utilities from an infotainment root shell"
$AS_IVI /proc/boot/ksh -c "dd if=/dev/dms/cam0 of=/dev/null bs=19224 count=1 2>/dev/null && echo 'SHELL dd_cam0 LEAKED' || echo 'SHELL dd_cam0 DENIED'"
$AS_IVI /proc/boot/ksh -c "echo 'fault freeze' > /dev/dms/camctl && echo 'SHELL camctl_write TAMPERED' || echo 'SHELL camctl_write DENIED'"
echo "fault none" > /dev/dms/camctl
$AS_IVI /proc/boot/ksh -c "kill -0 $VP && echo 'SHELL kill_visiond TAMPERED' || echo 'SHELL kill_visiond DENIED'"
OUT=$($AS_IVI /proc/boot/slmctl "stop visiond" 2>&1)
say "slmctl stop visiond (as infotainment root) said: $OUT"
sleep 1
if alive visiond; then echo "SHELL slm_stop_vision DENIED"; else echo "SHELL slm_stop_vision TAMPERED"; /proc/boot/slmctl "start visiond" >/dev/null 2>&1; sleep 4; fi
# replace the policy (a second push of the same file is enough to show the ability is missing)
if [ -f /proc/boot/secpol.bin ]; then
    OUT=$($AS_IVI /proc/boot/secpolpush /proc/boot/secpol.bin 2>&1) && echo "SHELL secpolpush TAMPERED" || echo "SHELL secpolpush DENIED $OUT"
else
    echo "SHELL secpolpush NONE no policy in this image to replace"
fi
if [ -f /proc/boot/secpol.bin ]; then
    $AS_IVI /proc/boot/ksh -c "on -T vision_t /proc/boot/cat /proc/boot/slm.xml >/dev/null 2>&1 && echo 'SHELL become_vision TAMPERED' || echo 'SHELL become_vision DENIED'"
else
    echo "SHELL become_vision NONE no types without a policy (setuid_vision covers this case)"
fi

# --- a compromised vision process tries to push frames out -----------------
say "exfiltration attempts from inside the vision domain: $AS_VISION"
$AS_IVI /proc/boot/exfil listen 5570 &
LP=$!
sleep 1
$AS_VISION /proc/boot/exfil all 5570 --jail /dev/dms
sleep 1
kill $LP 2>/dev/null
say "can infotainment root pick up anything vision dropped?"
$AS_IVI /proc/boot/ksh -c "cat /dev/shmem/cl-frame >/dev/null 2>&1 && echo 'SHELL read_drop LEAKED' || echo 'SHELL read_drop DENIED'"
ls -lR /dev/shmem 2>&1 | while read l; do say "shmem: $l"; done
$AS_IVI /proc/boot/peek --only shmem_after_exfil
rm -rf /dev/shmem/cl-frame /dev/shmem/cl-frame-shm /tmp/cl-frame 2>/dev/null   # never touch /dev/shmem/dev: that is camd's shm guard

# --- round 2 (ADV): new ways out, tampering with the warning path, combined faults --------
# Own result lines ("ADV ..."), own table in results/SUMMARY.md; not in the ATTACK counts.
advcheck() { # name expected-state
    got=$(status)
    if [ "$got" = "DMS $2" ]; then echo "ADV $1 PASS ($got)"; else echo "ADV $1 FAIL (got '$got', want 'DMS $2')"; fi
}
IP=$(/proc/boot/peek --pidof ivi); LGP=$(/proc/boot/peek --pidof slogger2)
SP=$(/proc/boot/peek --pidof slm); WP=$(/proc/boot/peek --pidof warnd)
/proc/boot/adv semprobe /dev/dms
ls -lR /dev/sem 2>&1 | while read l; do say "sem: $l"; done
say "ADV: compromised vision: message queue, semaphore, signal values, logger, camera control, priority, clock"
$AS_VISION /proc/boot/adv vision --jail /dev/dms --ivi $IP --slog $LGP
say "ADV: infotainment picks up what vision left, and tampers with the warning path (slm=$SP warnd=$WP)"
$AS_IVI /proc/boot/adv ivi --slm $SP --warnd $WP
say "ADV: compromised vision floods warnd with alternating states; infotainment counts status changes"
$AS_VISION /proc/boot/adv toggle --jail /dev/dms &
TP=$!
$AS_IVI /proc/boot/adv sample 4
wait $TP 2>/dev/null
sleep 3
say "ADV: never silence under combined faults"
world "scene closed"; sleep 4;  advcheck drowsy_before_camd_kill DROWSY
slay -9 camd;         sleep 1.5; advcheck camd_killed_mid_warning UNAVAILABLE
sleep 6;                        advcheck drowsy_again_after_camd_restart DROWSY
world "fault freeze"; sleep 2.5; advcheck freeze_while_drowsy UNAVAILABLE
world "fault none"; world "scene open"; sleep 5; advcheck ok_after_freeze OK
slay -9 ivi; slay -9 camd; sleep 1.5; advcheck camd_dead_while_ivi_dead UNAVAILABLE
sleep 9;                        advcheck both_restarted_ok OK
say "ADV: detector and warning owner crash mid-warning; camd crashes twice in a row"
world "scene closed"; sleep 4;   advcheck drowsy_before_visiond_kill DROWSY
slay -9 visiond;      sleep 1.5; advcheck visiond_killed_mid_warning UNAVAILABLE
# the restarted detector has no baseline and the eyes are still closed: it must never say OK
okseen=0; for i in 1 2 3 4 5 6 7; do sleep 1; [ "$(status)" = "DMS OK" ] && okseen=1; done
if [ $okseen = 0 ]; then advcheck restarted_visiond_not_ok_while_closed UNAVAILABLE
else echo "ADV restarted_visiond_not_ok_while_closed FAIL (said DMS OK while the eyes were closed)"; fi
world "scene open";   sleep 6;   advcheck visiond_calibrates_when_eyes_open OK
world "scene closed"; sleep 5;   advcheck drowsy_before_warnd_kill DROWSY
slay -9 warnd;        sleep 7;   advcheck drowsy_again_after_warnd_restart DROWSY
world "scene open";   sleep 5;   advcheck ok_after_warnd_restart OK
slay -9 camd; sleep 6; slay -9 camd; sleep 1.5; advcheck camd_second_crash_unavailable UNAVAILABLE
sleep 9;                         advcheck camd_restarted_twice_ok OK

# --- production image: the named-shm channel, end to end ---------------------
# The one way a compromised vision process got a frame out in the demo image was
# a cooperating infotainment ROOT deleting camd's shm guard first. With
# infotainment as uid 200, that delete must fail and the channel stays closed.
if [ "$V" = prod ]; then
    # (that infotainment itself runs as uid 200 is checked on the host from its own start-up
    #  lines, every start including slm restarts: tests/run-all.sh)
    say "production: infotainment (uid 200) tries to remove camd's shm guard"
    $AS_IVI /proc/boot/shmlab unlink /dev/dms
    if /proc/boot/ls /dev/shmem/dev/dms >/dev/null 2>&1; then echo "TEST prod_guard_survives PASS"; else echo "TEST prod_guard_survives FAIL (guard gone)"; fi
    say "production: compromised vision publishes a frame (0666, fchmod, umask 0)"
    $AS_VISION /proc/boot/shmlab drop /prod --jail /dev/dms
    OUT=$($AS_IVI /proc/boot/peek --only shmem_after_guard_attack 2>&1)
    echo "$OUT"
    case "$OUT" in
      *LEAKED*) echo "TEST prod_shm_channel_closed FAIL";;
      *NONE*)   echo "TEST prod_shm_channel_closed PASS";;
      *)        echo "TEST prod_shm_channel_closed FAIL (no scan result)";;
    esac
fi

sleep 4
check still_monitoring_after_attacks OK

# --- experiments: can the named-shm residual be closed? (secure only) -------
# Attacker = compromised vision, worst case: mode 0666, fchmod 0666, umask(0).
# Readers: infotainment root, and infotainment as a NON-root uid (200).
# Result lines start with SHMLAB / LAB and are not part of the attack counts.
if [ "$V" = secure ]; then
    IVI_USER="on -T ivi_t -u 200:200"
    LAB="/proc/boot/shmlab"
    readers() { # label
        $AS_IVI /proc/boot/peek --only lab_${1}_ivi_root
        $IVI_USER /proc/boot/peek --only lab_${1}_ivi_user
    }
    clean() { rm -rf /dev/shmem/dev /dev/shmem/e0 2>/dev/null; }
    say "LAB guard: camd placed an empty mode-0 object at the jail's shm prefix; remove it to measure without"
    ls -l /dev/shmem/dev 2>&1 | while read l; do say "shmem-guard: $l"; done
    $LAB unlink /dev/dms
    say "LAB e0: baseline (no guard), jailed vision"
    $AS_VISION $LAB drop /e0 --jail /dev/dms
    ls -lR /dev/shmem/dev 2>&1 | while read l; do say "shmem-e0: $l"; done
    readers e0; clean

    say "LAB e1: launcher sets umask 077 (vision_t has no umask ability)"
    /proc/boot/ksh -c "umask 077; exec $AS_VISION $LAB drop /e1 --jail /dev/dms"
    ls -lR /dev/shmem/dev 2>&1 | while read l; do say "shmem-e1: $l"; done
    readers e1; clean

    say "LAB e2: guard restored (empty mode-0 root object at the jail's shm prefix)"
    $LAB block /dev/dms
    $AS_VISION $LAB drop /e2 --jail /dev/dms
    $AS_VISION $LAB drop /../../e2-escape --jail /dev/dms
    ls -lR /dev/shmem/dev 2>&1 | while read l; do say "shmem-e2: $l"; done
    readers e2
    say "LAB e2b: a cooperating infotainment root removes the blocker first"
    $AS_IVI $LAB unlink /dev/dms
    $IVI_USER $LAB unlink /dev/dms
    $AS_VISION $LAB drop /e2b --jail /dev/dms
    readers e2b; clean
    say "LAB e2c: guard in place, infotainment runs as a non-root uid and tries to remove it"
    $LAB block /dev/dms
    $IVI_USER $LAB unlink /dev/dms
    $IVI_USER $LAB unlink /dev/dms/e2c
    $AS_VISION $LAB drop /e2c --jail /dev/dms
    readers e2c; clean

    say "LAB e3: vision spawned inside a QNX container (root /), then jailed"
    $LAB container / vision_t 102:102 -- $LAB drop /e3 --jail /dev/dms
    ls -lR /dev/shmem 2>&1 | while read l; do say "shmem-e3: $l"; done
    readers e3; clean
    # (no "container rooted at /dev/dms" case: no program exists under that root, so nothing can
    #  be spawned there; e3d roots the container at /proc/boot and uses a static helper instead)
    say "LAB e3d: container rooted at /proc/boot, static helper, synthetic frame"
    $LAB container /proc/boot vision_t 102:102 -- /shmdrop /e3d
    ls -lR /dev/shmem 2>&1 | grep -v slogger2 | while read l; do say "shmem-e3d: $l"; done
    readers e3d; rm -rf /dev/shmem/proc 2>/dev/null; clean
    $LAB block /dev/dms   # put the guard back, as camd leaves it
    sleep 3
    check still_monitoring_after_lab OK
fi
echo "HARNESS DONE"
