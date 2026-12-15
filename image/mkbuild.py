#!/usr/bin/env python3
"""Generate the QNX IFS buildfile + slm config for one image variant.

  secure : secpolpush + every long-lived process started with a type; infotainment as ROOT (the demo)
  prod   : secure, but infotainment runs as a non-root uid (200): the production recommendation
  naive  : byte-identical binaries, same users, same launch order, NO policy
  gen    : secpolgenerate in learning mode (used once to bootstrap the policy)

Usage: mkbuild.py VARIANT ARCH OUTDIR [--harness FILE]
SPDX-License-Identifier: Apache-2.0
"""
import argparse, os, textwrap

ap = argparse.ArgumentParser()
ap.add_argument('variant', choices=['secure', 'prod', 'naive', 'gen'])
ap.add_argument('arch', choices=['x86_64', 'aarch64le'])
ap.add_argument('outdir')
# mkifs runs where this repo is mounted: /work in our SDP container, or set CL_ROOT=$PWD
R = os.environ.get('CL_ROOT', '/work').rstrip('/')
ap.add_argument('--harness', default='image/harness.sh')
a = ap.parse_args()
V, ARCH = a.variant, a.arch
typed = V in ('secure', 'prod', 'gen')

def T(t):
    """`on -T type` prefix only on typed images."""
    return f'on -T {t} ' if typed else ''

def slm_type(t):
    return f'<SLM:type>{t}</SLM:type>' if typed else ''

# uids: camd 101, visiond 102, warnd 103, harness/test 0, infotainment 0 (root!)
comps = [
    ('camd',    'camd',    '-r /dev/dms -U 101:101', 'cam_t', None,   3),
    ('warnd',   'warnd',   '-l /dev/ser2 -g 16,20 -U 103:103', 'warn_t', None, 1),
    ('visiond', 'visiond', '-r /dev/dms',      'vision_t', '102:102', 3),
    ('ivi',     'ivi',     '',                 'ivi_t',    '200:200' if V == 'prod' else '0:0', 8),
]
slm = ['<SLM:system>']
for name, cmd, args, typ, user, backoff in comps:
    slm.append(f'  <SLM:component name="{name}">')
    slm.append(f'    <SLM:command>/proc/boot/{cmd}</SLM:command>')
    if args:
        slm.append(f'    <SLM:args>{args}</SLM:args>')
    if typed:
        slm.append(f'    {slm_type(typ)}')
    if user:
        slm.append(f'    <SLM:user>{user}</SLM:user>')
    if name in ('camd', 'visiond'):
        # processes that hold pixels get no console connection at all
        for io in ('stdin', 'stdout', 'stderr'):
            slm.append(f'    <SLM:{io}>/dev/null</SLM:{io}>')
    slm.append(f'    <SLM:repair backoff="{backoff}">restart</SLM:repair>')
    slm.append('  </SLM:component>')
slm.append('</SLM:system>')

if ARCH == 'x86_64':
    boot = textwrap.dedent('''\
        [virtual=x86_64,multiboot] .bootstrap = {
         startup-x86 -D 8250.3f8.115200
         PATH=/proc/boot LD_LIBRARY_PATH=/proc/boot procnto-smp-instr -v
        }''')
    console = textwrap.dedent(f'''\
         {T('console_t')}/proc/boot/devc-ser8250 -F -b115200 -e 0x3f8,4 &
         waitfor /dev/ser1
         reopen /dev/ser1
         {T('clusterdev_t')}/proc/boot/devc-ser8250 -u2 -F -b115200 0x2f8,3 &
         waitfor /dev/ser2''')
    loader = '/usr/lib/ldqnx-64.so.2=ldqnx-64.so.2'
    serbin = 'devc-ser8250'
else:
    raise SystemExit('aarch64le images come from the Pi 5 BSP; see HARDWARE-BRINGUP.md')

pre = ''
if V == 'gen':
    pre = textwrap.dedent('''\
         secpolgenerate -u -t 100
         secpolpush''')
elif V in ('secure', 'prod'):
    pre = ' secpolpush'

script = f'''{boot}
[+script] .script = {{
 display_msg "Closed Loop {V} image"
{pre}
{console}
 {T('slogger_t')}/proc/boot/slogger2 &
 waitfor /dev/slog 5
 {T('random_t')}/proc/boot/random &
 waitfor /dev/random 5
 {T('pipe_t')}/proc/boot/pipe &
 waitfor /dev/pipe 5
 {T('iosock_t')}/proc/boot/io-sock &
 waitfor /dev/socket 10
 ifconfig lo0 127.0.0.1 up
 {T('gpio_t')}/proc/boot/fakegpio &
 waitfor /dev/gpio/msg 5
 slm -b 1 -R 60/min /proc/boot/slm.xml &
 waitfor /dev/dms/status 10
 {T('test_t')}/proc/boot/ksh /proc/boot/harness.sh {V}
}}

[perms=0555]
{loader}
libc.so.6
libgcc_s.so.1
libm.so.3
libsocket.so.4
libexpat.so.2
libslog2.so.1
libz.so.2
libjail.so.1
libqh.so.1
libfsnotify.so.1
libqcrypto.so.1.0
libslog2parse.so.1
qcrypto-openssl-3.so
libcrypto.so.3
libcontainer.so.1
[perms=0444] /etc/qcrypto.conf={{
openssl-3 tags=*
}}
{'libsecpol.so.1=libsecpol-gen.so.1' if V == 'gen' else 'libsecpol.so.1'}
{'secpolgenerate' if V == 'gen' else ''}
secpolpush
secpol
{serbin}
pipe
slogger2
slog2info
random
io-sock
ifconfig
slm
slmctl
on
pidin
slay
ksh
toybox
[type=link] cat=toybox
[type=link] echo=toybox
[type=link] sleep=toybox
[type=link] grep=toybox
[type=link] ls=toybox
[type=link] chmod=toybox
[type=link] chown=toybox
[type=link] id=toybox
[type=link] rm=toybox
[type=link] wc=toybox
[type=link] cut=toybox
[type=link] dd=toybox
[type=link] tail=toybox
[type=link] head=toybox
camd={R}/build/{ARCH}/camd
visiond={R}/build/{ARCH}/visiond
warnd={R}/build/{ARCH}/warnd
ivi={R}/build/{ARCH}/ivi
peek={R}/build/{ARCH}/peek
exfil={R}/build/{ARCH}/exfil
adv={R}/build/{ARCH}/adv
shmlab={R}/build/{ARCH}/shmlab
shmdrop={R}/build/{ARCH}/shmdrop
fakegpio={R}/build/{ARCH}/fakegpio
[perms=0444] slm.xml={R}/{a.outdir}/slm-{V}.xml
[perms=0555] harness.sh={R}/{a.harness}
'''
if V in ('secure', 'prod'):
    script += f'[perms=0444] secpol.bin={R}/{a.outdir}/secpol.bin\n'

os.makedirs(a.outdir, exist_ok=True)
open(os.path.join(a.outdir, f'{V}.build'), 'w').write(script)
open(os.path.join(a.outdir, f'slm-{V}.xml'), 'w').write('\n'.join(slm) + '\n')
print(f'wrote {a.outdir}/{V}.build and slm-{V}.xml')
