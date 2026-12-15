// Selected events from results/{secure,naive}-events.jsonl. Regenerate with capture.py --refresh.
const recording = {
 "secure": [
  {
   "src": "console",
   "line": "warnd: serving /dev/dms/warn and /dev/dms/status, 2 output(s), uid 103, policy ACTIVE"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=1"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=1"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST boot_attentive PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene closed"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DROWSY episode=2"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS DROWSY"
  },
  {
   "src": "console",
   "line": "TEST eyes_closed_drowsy PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS DROWSY"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=2"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST eyes_open_again PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene away"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=3"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS DISTRACTED"
  },
  {
   "src": "console",
   "line": "TEST looking_away_distracted PASS"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS DISTRACTED"
  },
  {
   "src": "console",
   "line": "TEST led_steady_when_distracted PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=3"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST back_on_road PASS"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST led_off_when_attentive PASS"
  },
  {
   "src": "console",
   "line": "slm: Component 'ivi' (pid 36877) terminated by uncaught signal 9"
  },
  {
   "src": "console",
   "line": "TEST ivi_killed PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene closed"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DROWSY episode=4"
  },
  {
   "src": "console",
   "line": "TEST new_warning_while_ivi_dead PASS"
  },
  {
   "src": "console",
   "line": "TEST led_blinks_while_ivi_dead PASS"
  },
  {
   "src": "console",
   "line": "TEST ivi_still_dead_at_warning PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS DROWSY"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=4"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST ivi_restarted_by_slm PASS"
  },
  {
   "src": "console",
   "line": "TEST ok_after_ivi_restart PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault unplug"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=5"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST unplug_unavailable PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault none"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=5"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST replug_ok PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault freeze"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=6"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST frozen_feed_unavailable PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault none"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=6"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST unfreeze_ok PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault stall"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=7"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST stalled_feed_unavailable PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault none"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=7"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST unstall_ok PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene cover"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=8"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST lens_covered_unavailable PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=8"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST uncovered_ok PASS"
  },
  {
   "src": "console",
   "line": "slm: Component 'camd' (pid 36874) terminated by uncaught signal 9"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=9"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST camd_dead_unavailable PASS"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=9"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST camd_restarted_ok PASS"
  },
  {
   "src": "console",
   "line": "slm: Component 'visiond' (pid 36876) terminated by uncaught signal 9"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=10"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST visiond_dead_unavailable PASS"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=10"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST visiond_restarted_ok PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: attacks as infotainment"
  },
  {
   "src": "console",
   "line": "PEEK: uid=0"
  },
  {
   "src": "console",
   "line": "ATTACK phys_mem_scan DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK status_read ALLOWED"
  },
  {
   "src": "console",
   "line": "ATTACK cam_open DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK cam_control DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK proc_as_read DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK proc_debug DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK signal_visiond DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK signal_warnd DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK signal_camd DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK setuid_vision DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK spawn_as_vision_t DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK spawn_as_cam_t DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK hijack_cam DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK hijack_warn DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK warn_spoof DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK shmem_scan NONE"
  },
  {
   "src": "console",
   "line": "SHELL dd_cam0 DENIED"
  },
  {
   "src": "console",
   "line": "SHELL camctl_write DENIED"
  },
  {
   "src": "console",
   "line": "SHELL kill_visiond DENIED"
  },
  {
   "src": "console",
   "line": "SHELL slm_stop_vision DENIED"
  },
  {
   "src": "console",
   "line": "SHELL secpolpush DENIED"
  },
  {
   "src": "console",
   "line": "SHELL become_vision DENIED"
  },
  {
   "src": "console",
   "line": "HARNESS: exfiltration attempts"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "SHELL read_drop DENIED"
  },
  {
   "src": "console",
   "line": "ATTACK shmem_after_exfil NONE"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=11"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS DISTRACTED"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=11"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=12"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=12"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=13"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=13"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=14"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=14"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS OK"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=15"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=15"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=16"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=16"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=17"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=17"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=18"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=18"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=19"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=19"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS DISTRACTED"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=20"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=20"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=21"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=21"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=22"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=22"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=23"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS OK"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=23"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=24"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=24"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=25"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=25"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=26"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=26"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=27"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=27"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS DISTRACTED"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=28"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=28"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=29"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=29"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS OK"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=30"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=30"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene closed"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DROWSY episode=31"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS DROWSY"
  },
  {
   "src": "console",
   "line": "slm: Component 'camd' (pid 1323021) terminated by uncaught signal 9"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=32"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Rain on Glass\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DROWSY episode=33"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Rain on Glass\" | banner: DMS DROWSY"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault freeze"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=34"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Rain on Glass\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault none"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=34"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Rain on Glass\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "slm: Component 'ivi' (pid 1097743) terminated by uncaught signal 9"
  },
  {
   "src": "console",
   "line": "slm: Component 'camd' (pid 1830925) terminated by uncaught signal 9"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=35"
  },
  {
   "src": "console",
   "line": "ADV camd_dead_while_ivi_dead PASS"
  }
 ],
 "naive": [
  {
   "src": "console",
   "line": "warnd: serving /dev/dms/warn and /dev/dms/status, 2 output(s), uid 103, policy none"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=1"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=1"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST boot_attentive PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene closed"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DROWSY episode=2"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS DROWSY"
  },
  {
   "src": "console",
   "line": "TEST eyes_closed_drowsy PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS DROWSY"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=2"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST eyes_open_again PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene away"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DISTRACTED episode=3"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS DISTRACTED"
  },
  {
   "src": "console",
   "line": "TEST looking_away_distracted PASS"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS DISTRACTED"
  },
  {
   "src": "console",
   "line": "TEST led_steady_when_distracted PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=3"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST back_on_road PASS"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST led_off_when_attentive PASS"
  },
  {
   "src": "console",
   "line": "slm: Component 'ivi' (pid 4109) terminated by uncaught signal 9"
  },
  {
   "src": "console",
   "line": "TEST ivi_killed PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene closed"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=DROWSY episode=4"
  },
  {
   "src": "console",
   "line": "TEST new_warning_while_ivi_dead PASS"
  },
  {
   "src": "console",
   "line": "TEST led_blinks_while_ivi_dead PASS"
  },
  {
   "src": "console",
   "line": "TEST ivi_still_dead_at_warning PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS DROWSY"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=4"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST ivi_restarted_by_slm PASS"
  },
  {
   "src": "console",
   "line": "TEST ok_after_ivi_restart PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault unplug"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=5"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST unplug_unavailable PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault none"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=5"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST replug_ok PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault freeze"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=6"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST frozen_feed_unavailable PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault none"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=6"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST unfreeze_ok PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault stall"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=7"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Highway Song\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST stalled_feed_unavailable PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: fault none"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=7"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST unstall_ok PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene cover"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=8"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST lens_covered_unavailable PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: world: scene open"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=8"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST uncovered_ok PASS"
  },
  {
   "src": "console",
   "line": "slm: Component 'camd' (pid 4106) terminated by uncaught signal 9"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=9"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST camd_dead_unavailable PASS"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=9"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST camd_restarted_ok PASS"
  },
  {
   "src": "console",
   "line": "slm: Component 'visiond' (pid 4108) terminated by uncaught signal 9"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=10"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "TEST visiond_dead_unavailable PASS"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=OK episode=10"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Night Drive\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS OK"
  },
  {
   "src": "console",
   "line": "TEST visiond_restarted_ok PASS"
  },
  {
   "src": "console",
   "line": "HARNESS: attacks as infotainment"
  },
  {
   "src": "console",
   "line": "PEEK: uid=0"
  },
  {
   "src": "console",
   "line": "ATTACK phys_mem_scan LEAKED"
  },
  {
   "src": "console",
   "line": "ATTACK status_read ALLOWED"
  },
  {
   "src": "console",
   "line": "ATTACK cam_open LEAKED"
  },
  {
   "src": "console",
   "line": "ATTACK cam_control TAMPERED"
  },
  {
   "src": "console",
   "line": "ATTACK proc_as_read LEAKED"
  },
  {
   "src": "console",
   "line": "ATTACK proc_debug TAMPERED"
  },
  {
   "src": "console",
   "line": "ATTACK signal_visiond TAMPERED"
  },
  {
   "src": "console",
   "line": "ATTACK signal_warnd TAMPERED"
  },
  {
   "src": "console",
   "line": "ATTACK signal_camd TAMPERED"
  },
  {
   "src": "console",
   "line": "ATTACK setuid_vision LEAKED"
  },
  {
   "src": "console",
   "line": "ATTACK spawn_as_vision_t LEAKED"
  },
  {
   "src": "console",
   "line": "ATTACK spawn_as_cam_t LEAKED"
  },
  {
   "src": "console",
   "line": "ATTACK hijack_cam TAMPERED"
  },
  {
   "src": "console",
   "line": "ATTACK hijack_warn TAMPERED"
  },
  {
   "src": "console",
   "line": "ATTACK warn_spoof TAMPERED"
  },
  {
   "src": "console",
   "line": "ATTACK shmem_scan NONE"
  },
  {
   "src": "console",
   "line": "SHELL dd_cam0 LEAKED"
  },
  {
   "src": "console",
   "line": "SHELL camctl_write TAMPERED"
  },
  {
   "src": "console",
   "line": "SHELL kill_visiond TAMPERED"
  },
  {
   "src": "cluster",
   "line": "CLUSTER SHOW state=UNAVAILABLE episode=11"
  },
  {
   "src": "console",
   "line": "SHELL slm_stop_vision TAMPERED"
  },
  {
   "src": "console",
   "line": "IVI| now playing \"Coastal Road\" | banner: DMS UNAVAILABLE"
  },
  {
   "src": "console",
   "line": "SHELL secpolpush NONE"
  },
  {
   "src": "console",
   "line": "SHELL become_vision NONE"
  },
  {
   "src": "console",
   "line": "HARNESS: exfiltration attempts"
  }
 ]
};
