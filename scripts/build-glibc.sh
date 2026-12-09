#!/usr/bin/env bash
# Build the NEWOS glibc sysdeps port from the pinned upstream tarball.
#
# Host-only build: NEWOS never compiles glibc on board. The triplet is
# x86_64-newos; the implementation reuses glibc's Linux x86-64 sysdep layer
# (NEWOS implements that syscall-number subset) with NEWOS overrides in
# sysdeps/newos/. See ports/glibc-newos/README.md and docs/glibc-port.md.
#
# Usage: ports/scripts/build-glibc.sh [--jobs N] [--prefix DIR]
set -euo pipefail

PORT_DIR="$(cd "$(dirname "$0")/../glibc-newos" && pwd)"
ROOT="$(cd "$PORT_DIR/../.." && pwd)"
BUILD="$ROOT/ports/build/glibc-newos"
SRC="$BUILD/glibc-2.44"
PREFIX="${PREFIX:-$BUILD/sysroot}"
JOBS="$(nproc)"
VERSION="2.44"
CC="${CC:-gcc}"
CXX="${CXX:-g++}"
# NEWOS kernel keeps SSE2 but does not enable AVX/XSAVE; build glibc for the
# baseline x86-64 ISA so static binaries do not #UD on NEWOS.
CFLAGS="${CFLAGS:--O2 -g -march=x86-64}"
CXXFLAGS="${CXXFLAGS:--O2 -g -march=x86-64}"

while [ $# -gt 0 ]; do
    case "$1" in
        --jobs)   JOBS="$2"; shift 2 ;;
        --prefix) PREFIX="$2"; shift 2 ;;
        *) echo "usage: $0 [--jobs N] [--prefix DIR]" >&2; exit 1 ;;
    esac
done

cd "$PORT_DIR"
( cd "$PORT_DIR" && sha256sum -c SHA256SUMS )

mkdir -p "$BUILD"
if [ ! -x "$SRC/configure" ] || [ ! -f "$SRC/sysdeps/newos/Implies" ]; then
    rm -rf "$SRC"
    tar -xf "$PORT_DIR/glibc-$VERSION.tar.xz" -C "$BUILD"
    cd "$SRC"
    for p in "$PORT_DIR"/patches/*.patch; do
        [ -f "$p" ] || continue
        echo "applying $(basename "$p")"
        patch -p1 --batch --forward < "$p"
    done
else
    echo "reusing patched sources: $SRC"
fi

mkdir -p "$PREFIX"
if [ ! -f "$BUILD/build/config.status" ]; then
    mkdir -p "$BUILD/build"
    cd "$BUILD/build"
    # Shared is enabled only because glibc 2.44 needs the generated
    # libc-modules.h from the shared-library machinery; NEWOS consumes the
    # static artefacts (libc.a, crt1.o, ...) only. ET_DYN/PT_INTERP are
    # rejected by the NEWOS ELF loader, so --disable-default-pie is mandatory.
    "$SRC/configure" \
        --host=x86_64-newos --build=x86_64-pc-linux-gnu \
        --target=x86_64-newos --prefix="$PREFIX" \
        --enable-static --disable-nls --disable-werror --disable-multilib \
        --disable-default-pie CC="$CC" CXX="$CXX" \
        CFLAGS="$CFLAGS" CXXFLAGS="$CXXFLAGS"
else
    cd "$BUILD/build"
fi

make -j"$JOBS"
make install

echo "glibc $VERSION (x86_64-newos) installed to $PREFIX"
echo "NOTE: building is not running. QEMU execution is the Stage 3 gate."
