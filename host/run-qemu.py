#!/usr/bin/env python3
"""Boot a Closed Loop IFS in QEMU (x86_64), stream the console, stop at "HARNESS DONE".

Respects the shared one-VM-at-a-time lock (/tmp/qnx-qemu.lock) used by
shared/qnx-env/qemu-boot.py.
  serial 1 = console            -> --log file
  serial 2 = cluster port (warnd's own device) -> TCP 127.0.0.1:<port> -> --cluster file
Both streams also go, line by line with host receive time, to --events (JSON lines)
for host/mirror.py. Host timestamps only order the replay; they are never shown.

Usage: run-qemu.py IMAGE.ifs --log console.log --cluster cluster.log [--events ev.jsonl] [--timeout 200]
SPDX-License-Identifier: Apache-2.0
"""
import argparse, fcntl, json, os, socket, subprocess, sys, time, selectors

ap = argparse.ArgumentParser()
ap.add_argument('image')
ap.add_argument('--log', required=True)
ap.add_argument('--cluster', required=True)
ap.add_argument('--events')
ap.add_argument('--port', type=int, default=5571)  # closed-loop owns 5570-5579
ap.add_argument('--timeout', type=float, default=200)
ap.add_argument('--mem', default='512')
ap.add_argument('--quiet', action='store_true')
a = ap.parse_args()

lock = open('/tmp/qnx-qemu.lock', 'w')
t0 = time.time()
fcntl.flock(lock, fcntl.LOCK_EX)
if time.time() - t0 > 1:
    print('[run-qemu] waited for another VM to finish', file=sys.stderr)
t_start = time.time()

cmd = ['qemu-system-x86_64', '-cpu', 'max', '-m', a.mem, '-smp', '2', '-display', 'none',
       '-serial', 'stdio', '-serial', f'tcp:127.0.0.1:{a.port},server=on,wait=off',
       '-no-reboot', '-net', 'none', '-kernel', a.image]
p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL)
os.set_blocking(p.stdout.fileno(), False)
sel = selectors.DefaultSelector()
sel.register(p.stdout, selectors.EVENT_READ, 'console')

clu = None
for _ in range(50):  # QEMU needs a moment to open the listening socket
    try:
        clu = socket.create_connection(('127.0.0.1', a.port), timeout=0.2)
        clu.setblocking(False)
        sel.register(clu, selectors.EVENT_READ, 'cluster')
        break
    except OSError:
        time.sleep(0.1)
if clu is None:
    print('[run-qemu] could not attach to the cluster serial port', file=sys.stderr)

log = open(a.log, 'wb')
cl = open(a.cluster, 'wb')
ev = open(a.events, 'w') if a.events else None
partial = {'console': b'', 'cluster': b''}
tail = b''
done = False

def emit(src, data):
    global tail, done
    (log if src == 'console' else cl).write(data)
    if src == 'console' and not a.quiet:
        sys.stdout.write(data.decode(errors='replace')); sys.stdout.flush()
    buf = partial[src] + data
    *lines, partial[src] = buf.split(b'\n')
    for ln in lines:
        s = ln.decode(errors='replace').rstrip('\r')
        if ev and s.strip():
            ev.write(json.dumps({'t': round(time.time() - t_start, 3), 'src': src, 'line': s}) + '\n')
            ev.flush()
        if src == 'console' and 'HARNESS DONE' in s:
            done = True

deadline = time.time() + a.timeout
while time.time() < deadline and p.poll() is None and not done:
    for key, _ in sel.select(timeout=0.5):
        try:
            data = key.fileobj.read() if key.data == 'console' else key.fileobj.recv(65536)
        except (BlockingIOError, InterruptedError):
            continue
        if not data:
            if key.data == 'cluster':
                sel.unregister(key.fileobj)
            continue
        emit(key.data, data)
time.sleep(0.3)
p.kill(); p.wait()
for f in (log, cl, ev):
    if f: f.close()
print(f'\n[run-qemu] {"finished" if done else "TIMEOUT"}', file=sys.stderr)
sys.exit(0 if done else 3)
