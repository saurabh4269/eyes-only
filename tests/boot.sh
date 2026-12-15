#!/bin/bash
# Build binaries + one image variant and boot it in QEMU. Fails fast.
# Usage: tests/boot.sh secure|prod|naive|gen [extra run-qemu args]
# SPDX-License-Identifier: Apache-2.0
set -euo pipefail
cd "$(dirname "$0")/.."
V=${1:?variant}; shift || true
# QNX SDP 8.0 tools: either already on PATH (source qnxsdp-env.sh first), or our container wrapper
if command -v qcc >/dev/null && command -v mkifs >/dev/null; then
  QNX=./tests/sdp-here.sh; export CL_ROOT=$PWD
else
  QNX=../../shared/qnx-env/qnx
  [ -x "$QNX" ] || QNX=${QNX_WRAPPER:?source qnxsdp-env.sh, or set QNX_WRAPPER to an SDP wrapper}
fi
mkdir -p build/img results
$QNX . 'make -s ARCH=x86_64' 2>&1 | grep -v -E '^(QNX_|MAKEFLAGS)' || true
[ -x build/x86_64/visiond ] || { echo "build failed"; exit 1; }
python3 image/mkbuild.py "$V" x86_64 build/img
if [ "$V" = secure ] || [ "$V" = prod ]; then
  rm -f build/img/secpol.bin
  $QNX . 'secpolcompile -o build/img/secpol.bin policy/closed-loop.policy' 2>&1 | grep -v -E '^(QNX_|MAKEFLAGS)' || true
  [ -s build/img/secpol.bin ] || { echo "policy compile failed"; exit 1; }
fi
rm -f build/img/$V.ifs
$QNX . "mkifs build/img/$V.build build/img/$V.ifs" 2>&1 | grep -v -E '^(QNX_|MAKEFLAGS)' || true
[ -s build/img/$V.ifs ] || { echo "mkifs failed"; exit 1; }
python3 host/run-qemu.py build/img/$V.ifs --log results/$V-console.log --cluster results/$V-cluster.log --events results/$V-events.jsonl --timeout 420 --quiet "$@"
