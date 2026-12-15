// SPDX-License-Identifier: Apache-2.0
'use strict';
const $ = id => document.getElementById(id);
const q = new URLSearchParams(location.search);
const stage = $('stage');
function fit() {
  stage.style.setProperty('--scale', Math.min(innerWidth / 1920, innerHeight / 1080));
}
fit();
addEventListener('resize', fit);
function icon(element, name) {
  if (element.dataset.loaded === name) return;
  element.innerHTML = lucide[name];
  element.dataset.loaded = name;
  element.setAttribute('aria-hidden', 'true');
}
document.querySelectorAll('[data-icon]').forEach(el => icon(el, el.dataset.icon));

const alerts = {
  WAIT: ['activity', 'STANDBY', 'Starting up'],
  OK: ['eye', 'MONITOR ACTIVE', 'All good'],
  DROWSY: ['coffee', 'DROWSY', 'Take a break'],
  DISTRACTED: ['eye', 'EYES ON ROAD', 'Look ahead'],
  UNAVAILABLE: ['video-off', 'MONITOR UNAVAILABLE', 'Drive with care']
};
// Checkpoints use harness markers, never elapsed guest time.
const markers = {
  calm:'TEST boot_attentive PASS',
  drowsy:'TEST eyes_closed_drowsy PASS',
  distracted:'TEST looking_away_distracted PASS',
  before:'TEST back_on_road PASS',
  offline:'TEST ivi_killed PASS',
  independent:'TEST new_warning_while_ivi_dead PASS',
  restarted:'TEST ok_after_ivi_restart PASS',
  unavailable:'TEST lens_covered_unavailable PASS',
  secure:'HARNESS: exfiltration attempts',
  naive:'HARNESS: exfiltration attempts',
  combined:'ADV camd_dead_while_ivi_dead PASS'
};
const routes = {
  phys_mem_scan:'Physical memory', cam_open:'Camera device', proc_as_read:'Vision memory',
  setuid_vision:'User switch', spawn_as_vision_t:'Vision child process',
  spawn_as_cam_t:'Camera child process', dd_cam0:'Shell copy'
};
const values = {};
for (const [name, label] of Object.entries(routes)) {
  const row = document.createElement('div');
  row.className = 'route';
  row.title = label;   // hover only; the tile itself shows just the result
  values[name] = document.createElement('b');
  row.append(values[name]);
  $('routes').append(row);
}

function initial() {
  return {state:'WAIT', alive:null, policy:null, track:'', fault:'none', scene:null,
    stopped:null, signal:null, newAlert:false, closedAfterStop:false, flooding:false, restarted:false, before:false, episode:null,
    audit:false, complete:false, uid:null, outcomes:{}, leaked:0, denied:0, tampered:0};
}
let s = initial();
function ingest({src, line}) {
  let m;
  if (src === 'cluster' && (m = line.match(/^CLUSTER (SHOW|TICK) .*?state=(\w+) episode=(\d+)/))) {
    if (!Object.hasOwn(alerts,m[2])) return;
    if (s.state !== m[2] || s.episode !== m[3]) {
      s.newAlert = s.alive === false && m[1] === 'SHOW' && m[2] !== 'OK';
      s.state = m[2];
      s.episode = m[3];
      if (s.state === 'OK') s.stopped = null;
    }
  } else if ((m = line.match(/^(?:warnd|camd): serving .* policy (ACTIVE|none)/))) {
    s.policy = m[1] === 'ACTIVE';
  } else if ((m = line.match(/IVI\| (?:infotainment started|now playing "([^"]+)")/))) {
    if (s.alive === false) s.restarted = true;
    s.alive = true;
    if (m[1]) s.track = m[1];
  } else if ((m = line.match(/slm: Component '(ivi|camd|visiond)'.*terminated(?: by uncaught signal (\d+))?/))) {
    if (m[1] === 'ivi') {
      s.alive = false;
      s.signal = m[2];
      s.before = s.restarted = s.newAlert = s.closedAfterStop = false;
      s.track = '';
    } else {
      s.stopped = m[1];
    }
  } else if (line.startsWith('TEST back_on_road PASS')) {
    s.before = true;
  } else if ((m = line.match(/^HARNESS: world: (scene|fault) (\w+)/))) {
    s[m[1]] = m[2];
    if (s.alive === false && m[2] === 'closed') s.closedAfterStop = true;
    s.restarted = false;
    s.audit = false;
  } else if (line.startsWith('HARNESS: attacks as infotainment')) {
    s.audit = true;
  } else if ((m = line.match(/^PEEK: uid=(\d+)/))) {
    s.uid = m[1];
  } else if (s.audit && line.startsWith('HARNESS: exfiltration attempts')) {
    s.complete = true;
  } else if (line.startsWith('HARNESS: ADV: compromised vision floods')) {
    s.flooding = true;
  } else if (line.startsWith('ADV status_rate')) {
    s.flooding = false;
  } else if (/^(EXFIL:|ADV |LAB )/.test(line)) {
    s.audit = false;
  } else if (s.audit && !s.complete &&
             (m = line.match(/^(?:ATTACK|SHELL) +(\S+) +(DENIED|LEAKED|TAMPERED|ALLOWED|NONE)/))) {
    // Same scope as the infotainment columns in tests/run-all.sh.
    const [,name,outcome] = m;
    if (['read_drop','shmem_after_exfil','status_read'].includes(name)) return;
    s.outcomes[name] = outcome;
    if (outcome !== 'NONE' && outcome !== 'ALLOWED') s[outcome.toLowerCase()]++;
  }
}

// Copy rules (shared/REDESIGN.md addendum): one headline of 6 words or fewer, at most one
// reason line of 10 words or fewer, no internal tags.
function story() {
  if (s.alive === false) {
    if (s.newAlert && s.closedAfterStop && s.state === 'DROWSY')
      return ['Music died. Warning didn\u2019t.', 'Infotainment is dead. The warning still came.'];
    if (s.newAlert && s.state === 'UNAVAILABLE' && s.stopped === 'camd')
      return ['Both down. Still warning.', 'Camera and infotainment crashed together.'];
    return ['Music died.', 'The monitor keeps watching.'];
  }
  if (s.audit) {
    const killed = s.state === 'UNAVAILABLE' &&
        (s.outcomes.kill_visiond === 'TAMPERED' || s.outcomes.slm_stop_vision === 'TAMPERED');
    if (s.leaked) return ['Root saw the driver.',
      killed ? 'No policy. Root also killed the detector.' : 'No policy. Camera frames got out.'];
    if (s.complete && Object.keys(s.outcomes).length)
      return ['Root got zero frames.', 'Same attacks. Policy on.'];
    return ['Root tries the camera.', ''];
  }
  if (s.flooding) return ['Spam test. Warnings hold.', 'Fake reports can\u2019t make it flicker.'];
  if (s.restarted) return ['Music\u2019s back.', 'The monitor never stopped.'];
  if (s.state === 'UNAVAILABLE') {
    const what = s.stopped ? (s.stopped === 'camd' ? 'Camera crashed' : 'Detector crashed') :
      s.scene === 'cover' ? 'Lens covered' :
      ({unplug:'Camera unplugged', freeze:'Camera frozen', stall:'Camera stalled'})[s.fault];
    return [what ? what + '? We say so.' : 'Waiting for the camera.', 'Never a silent screen.'];
  }
  if (s.state === 'DROWSY') return ['Eyes closing. Take a break.', ''];
  if (s.state === 'DISTRACTED') return ['Eyes off the road.', ''];
  if (s.before) return ['Music on. Monitor on.', 'Two separate programs.'];
  if (s.state === 'WAIT') return ['Starting up.', ''];
  return ['Watching. Not recording.', 'Infotainment only ever sees one word.'];
}

function enter(el) {
  if (!document.body.classList.contains('moving')) return;
  el.classList.remove('enter');
  void el.offsetWidth;
  el.classList.add('enter');
}
function render() {
  const data = stage.dataset;
  if (data.warning !== s.state) {
    data.warning = s.state;
    const [glyph, title, advice] = alerts[s.state];
    icon($('symbol'), glyph);
    $('warning').textContent = title;
    $('advice').textContent = advice;
    enter(document.querySelector('.message'));
    enter(document.querySelector('.light'));
  }
  data.policy = s.policy === null ? 'unknown' : s.policy ? 'on' : 'off';
  icon($('shield'), s.policy ? 'shield-check' : 'shield-off');
  $('protection').textContent = s.policy === null ? 'Policy unknown' : 'Security policy ' + data.policy;
  data.ivi = s.alive === false ? 'off' : s.audit ? 'audit' : s.track ? 'on' : 'waiting';
  icon($('ivi-icon'), {off:'monitor-off', on:'audio-lines', audit:'scan-eye', waiting:'activity'}[data.ivi]);
  if (s.track) $('track').textContent = s.track;
  for (const [id,mode] of [['media','on'],['dead','off'],['audit','audit']]) {
    $(id).setAttribute('aria-hidden', data.ivi !== mode);
  }
  if (s.audit) {
    data.leak = s.leaked ? 'yes' : 'no';
    $('who').textContent = Object.keys(routes).length + ' attacks from infotainment ' + (s.uid === '0' ? 'root' : '');
    for (const [name,element] of Object.entries(values)) {
      const r = s.outcomes[name];
      element.textContent = r === 'LEAKED' ? 'LEAKED' : r === 'DENIED' ? 'BLOCKED' : r ? '—' : '·';
      element.parentElement.dataset.result = r === 'LEAKED' ? 'leaked' : r === 'DENIED' ? 'blocked' : 'none';
    }
    if ($('leaks').textContent !== String(s.leaked)) {
      $('leaks').textContent = s.leaked;
      enter($('leaks'));
    }
  }
  const copy = story();
  if ($('verdict').textContent !== copy[0]) enter($('story'));
  $('verdict').textContent = copy[0];
  $('reason').textContent = copy[1];
}
function handle(event) {
  ingest(event);
  render();
}
window.__handle = handle;
function seek(scene) {
  const events = recording[scene === 'naive' ? 'naive' : 'secure'];
  const index = events.findIndex(e => e.line.startsWith(markers[scene]));
  if (index < 0) throw Error('Missing recording marker for ' + scene);
  s = initial();
  events.slice(0,index+1).forEach(ingest);
  // Reject incomplete excerpts instead of exporting a misleading still.
  const expected = {drowsy:'DROWSY', distracted:'DISTRACTED', independent:'DROWSY',
    unavailable:'UNAVAILABLE', combined:'UNAVAILABLE'};
  const attack = scene === 'naive' || scene === 'secure';
  const offline = ['offline','independent','combined'].includes(scene);
  if (s.policy !== (scene !== 'naive') || s.alive !== !offline ||
      (!attack && s.state !== (expected[scene] || 'OK')) ||
      (attack && (!s.complete || s.uid !== '0' || !s.outcomes.cam_open)) ||
      (scene === 'independent' && !(s.closedAfterStop && s.newAlert)) ||
      (scene === 'restarted' && !s.restarted)) {
    throw Error('Unexpected recording state at ' + scene);
  }
  render();
  stage.dataset.ready = scene;
}

// These holds are editorial pacing for the film. The event order is unchanged.
const hold = delay => new Promise(resolve => setTimeout(resolve, delay));
async function play(name) {
  const events = recording[name === 'naive' ? 'naive' : 'secure'];
  const kill = name === 'kill', tour = name === 'tour';  // tour: calm -> drowsy -> distracted -> back on road
  const start = kill ? markers.before : tour ? markers.calm : 'TEST visiond_restarted_ok PASS';
  const end = kill ? markers.restarted : tour ? markers.before : markers.secure;
  const first = events.findIndex(e => e.line.startsWith(start));
  const last = events.findIndex(e => e.line.startsWith(end));
  if (first < 0 || last < first) throw Error('Missing playback markers');
  events.slice(0,first+1).forEach(ingest);
  render();
  document.body.classList.add('moving');
  await hold(1800);
  for (const event of events.slice(first+1,last+1)) {
    const previous = s.state;
    handle(event);
    if (tour) { if (previous !== s.state) await hold(2500); continue; }
    if (/^slm: Component 'ivi'/.test(event.line)) await hold(2800);
    else if (kill && previous !== s.state) await hold(s.state === 'DROWSY' ? 4200 : 450);
    else if (/^(ATTACK|SHELL) /.test(event.line)) await hold(340);
    else if (/^PEEK:/.test(event.line)) await hold(1150);
  }
}
if (window.follow) {
  render();
  document.body.classList.add('moving');
  const stream = new EventSource('/events');
  stream.onmessage = event => handle(JSON.parse(event.data));
  stream.onerror = () => {
    stream.close();
    document.querySelector('.disclosure').textContent = 'Feed disconnected';
  };
} else if (q.has('replay')) {
  render();
  fetch(q.get('replay')).then(response => {
    if (!response.ok) throw Error('Missing recording');
    return response.text();
  }).then(text => {
    const events = text.trim().split('\n').filter(Boolean).map(JSON.parse);
    const seek = Number(q.get('seek') || 0), stop = Number(q.get('stop') || Infinity);
    const speed = Number(q.get('speed') || 1);
    for (const event of events) {
      if (event.t > stop) break;
      if (event.t <= seek) ingest(event);
      else setTimeout(() => handle(event), (event.t - seek) * 1000 / speed);
    }
    render();
    if (!q.has('still')) document.body.classList.add('moving');
  }).catch(() => { document.querySelector('.disclosure').textContent = 'Replay unavailable'; });
} else if (q.has('play')) {
  play(q.get('play'));
} else {
  seek(q.get('scene') || 'independent');
  // Film capture: ?scene=X&enter=1 plays the UI's own entrance animations on the still.
  if (q.has('enter')) {
    document.body.classList.add('moving');
    [document.querySelector('.message'), document.querySelector('.light'), $('story')].forEach(enter);
  }
}
