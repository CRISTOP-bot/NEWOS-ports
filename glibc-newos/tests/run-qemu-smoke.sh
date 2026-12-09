#!/usr/bin/env bash
# Boot NEWOS in QEMU and run the glibc static smoke binary.
# Requires: qemu-system-x86_64, a built kernel, and glibchello embedded in
# the initramfs (see Makefile/initramfs.c temporary wiring) or present in /bin.
#
# Usage: ports/glibc-newos/tests/run-qemu-smoke.sh [kernel-elf]
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../../.." && pwd)"
KERNEL="${1:-$ROOT/build/images/newos-x86_64.elf}"
LOG="$(mktemp /tmp/opencode/glibc-qemu.XXXXXX.log)"

if ! command -v qemu-system-x86_64 >/dev/null; then
    echo "qemu-system-x86_64 not found" >&2
    exit 2
fi

printf '/bin/glibchello\nexit\n' | timeout 60 qemu-system-x86_64 \
    -kernel "$KERNEL" \
    -serial stdio -no-reboot -m 256M -display none \
    -device isa-debug-exit,iobase=0xf4 -monitor none \
    >"$LOG" 2>&1 || true

cat "$LOG"
if grep -q "glibc: argc=" "$LOG"; then
    echo "GLIBC_SMOKE=PASS"
    exit 0
fi
echo "GLIBC_SMOKE=FAIL (log: $LOG)" >&2
exit 1
