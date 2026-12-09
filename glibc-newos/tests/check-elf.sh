#!/usr/bin/env bash
# Compile the static glibc smoke program and verify it against the NEWOS
# ELF64 loader profile (docs/abi.md). This checks the binary contract only;
# it does not claim execution on NEWOS. Running it is the Stage 3 gate and
# needs a booted image (QEMU is not available in every build sandbox).
#
# Usage: check-elf.sh [path-to-built-hello]
set -euo pipefail
export LC_ALL=C   # readelf messages are localised; keep the patterns stable

PORT_DIR="$(cd "$(dirname "$0")/.." && pwd)"
ROOT="$(cd "$PORT_DIR/../.." && pwd)"
PREFIX="${PREFIX:-$ROOT/ports/build/glibc-newos/sysroot}"
OUT="${1:-$ROOT/ports/build/glibc-newos/glibc-hello}"

CC="${CC:-gcc}"
# glibc installs headers at $PREFIX/include and crt1.o/libc.a at $PREFIX/lib
# (not the <sysroot>/usr/{include,lib} layout gcc assumes for --sysroot).
"$CC" -static -O2 -I"$PREFIX/include" -B"$PREFIX/lib/" \
    -o "$OUT" "$PORT_DIR/tests/hello.c"

fail=0
check() { # $1 = description, $2 = command that must succeed
    if "$2" >/dev/null 2>&1; then
        printf 'ok: %s\n' "$1"
    else
        printf 'FAIL: %s\n' "$1"
        fail=1
    fi
}

check "ET_EXEC"      sh -c "readelf -h '$OUT' | grep -q 'Type:.*EXEC'"
check "x86-64 ELF64" sh -c "readelf -h '$OUT' | grep -q 'ELF64.*x86-64'"
check "static"       sh -c "! readelf -l '$OUT' | grep -q INTERP"
check "no PT_DYNAMIC" sh -c "! readelf -l '$OUT' | grep -q DYNAMIC"

entry=$(readelf -h "$OUT" | awk '/Entry point address/ {print $4}')
if [ -n "$entry" ] && [ "$entry" != "0x0" ]; then
    printf 'ok: entry point %s\n' "$entry"
else
    printf 'FAIL: no usable entry point\n'
    fail=1
fi

readelf -lW "$OUT" | grep -E 'LOAD|INTERP' || true
exit "$fail"
