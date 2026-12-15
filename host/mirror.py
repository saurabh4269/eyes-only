#!/usr/bin/env python3
"""Serve the host-side cluster mirror (host/cluster.html).

  --follow FILE   tail an events file written live by host/run-qemu.py --events
  --replay FILE   replay a recorded events file at recorded pace (--speed N)

Open http://127.0.0.1:5572/ . Only renders what the QNX guest printed.
SPDX-License-Identifier: Apache-2.0
"""
import argparse, http.server, json, os, socketserver, threading, time

ap = argparse.ArgumentParser()
g = ap.add_mutually_exclusive_group(required=True)
g.add_argument('--follow')
g.add_argument('--replay')
ap.add_argument('--speed', type=float, default=1.0)
ap.add_argument('--port', type=int, default=5572)
a = ap.parse_args()
HERE = os.path.dirname(os.path.abspath(__file__))


def events():
    path = a.follow or a.replay
    while not os.path.exists(path):
        time.sleep(0.2)
    with open(path) as f:
        start, t_first = time.time(), None
        while True:
            line = f.readline()
            if not line:
                if a.replay:
                    return
                time.sleep(0.1)
                continue
            ev = json.loads(line)
            if a.replay:
                t_first = ev['t'] if t_first is None else t_first
                wait = start + (ev['t'] - t_first) / a.speed - time.time()
                if wait > 0:
                    time.sleep(wait)
            yield ev


class H(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_GET(self):
        if self.path.startswith('/events'):
            self.send_response(200)
            self.send_header('Content-Type', 'text/event-stream')
            self.send_header('Cache-Control', 'no-cache')
            self.end_headers()
            try:
                for ev in events():
                    self.wfile.write(f'data: {json.dumps(ev)}\n\n'.encode())
                    self.wfile.flush()
            except (BrokenPipeError, ConnectionResetError):
                pass
            return
        if self.path in ('/', '/index.html'):
            self.path = '/cluster.html'
        return super().do_GET()

    def translate_path(self, path):
        return os.path.join(HERE, os.path.basename(path.split('?')[0]))


class TS(socketserver.ThreadingMixIn, http.server.HTTPServer):
    daemon_threads = True
    allow_reuse_address = True


print(f'cluster mirror on http://127.0.0.1:{a.port}/')
TS(('127.0.0.1', a.port), H).serve_forever()
