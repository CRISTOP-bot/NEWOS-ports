# glibc for NEWOS — pinned upstream source

**Stage 1 built; Stage 3 (running on NEWOS) not yet proven.** glibc 2.44
builds and installs for the `x86_64-newos` triplet via
`../scripts/build-glibc.sh`: `libc.a`, `crt1.o` and the headers exist, and
`tests/hello.c` links as a static `ET_EXEC` that passes `tests/check-elf.sh`.
There is still no glibc-built binary inside the NEWOS image and no QEMU run
(the sandbox has no `qemu-system-x86_64`). See `../../docs/glibc-port.md`
for the staged plan, the syscall inventory and the acceptance gates. Do not
describe NEWOS programs as running on glibc until a boot test passes.

## Provenance

- Upstream: <https://ftp.gnu.org/gnu/glibc/glibc-2.44.tar.xz>
- Release: **glibc 2.44** (tarball dated 2026-07-25), pinned byte-for-byte in
  this directory so normal builds stay offline.
- PGP signature: the upstream `glibc-2.44.tar.xz.sig` was verified against
  `https://ftp.gnu.org/gnu/gnu-keyring.gpg`. GPG reports `Firma correcta` /
  "Good signature" by Andreas K. Huettel, with the signer key flagged as
  expired in the current keyring. The signature itself is valid for the
  pinned bytes; the SHA-256 in `SHA256SUMS` is the reproducible pin used by
  the build.
- License: glibc is LGPL-2.1-or-later with GPL-covered components. The exact
  upstream texts are kept verbatim here (`COPYING.LIB`, `COPYING.LESSERv2`,
  `COPYINGv2`, `COPYINGv3`) and inside the tarball. Any redistribution must
  keep these notices and honour the corresponding source offer.

## Layout

```
ports/glibc-newos/
├── glibc-2.44.tar.xz   upstream release tarball (20 620 544 bytes)
├── SHA256SUMS          reproducible pin (tarball + licence texts)
├── README.md           this file
├── COPYING*            upstream licence texts, verbatim
└── patches/
    └── 0001-newos-sysdeps-base.patch
```

The host build recipe is `../scripts/build-glibc.sh`; it verifies the pin,
extracts into `ports/build/glibc-newos/`, applies the patch, configures with
`--host=x86_64-newos --disable-default-pie` and installs into a private
sysroot. Extracted sources are generated build output, not vendored.

`--disable-shared` is deliberately **not** used: glibc 2.44 fails to generate
`libc-modules.h` in a static-only build even with a native Linux host.
Shared objects are built for the host, but NEWOS consumes only the static
artefacts (`libc.a`, `crt1.o`, ...); `ET_DYN`/`PT_INTERP` are rejected by the
NEWOS loader anyway.

## Target triplet decision (Stage 0)

- Triplet: `x86_64-newos` for glibc's `--host`/`--target` configure logic.
- Compiler: the host-side `x86_64-elf-gcc` from `toolchain/out` (same AMD64
  psABI and the `syscall` instruction; the OS name only selects
  `sysdeps/newos/` inside glibc).
- First build is **static-only** (`--disable-shared`): NEWOS's ELF loader
  rejects `ET_DYN`/`PT_INTERP` and `SYS_MMAP` has no file-backed mappings, so
  `ld.so` is out of scope until a later milestone.

That configure line cannot succeed until Stage 1 adds `sysdeps/newos/` and a
host build recipe; attempting it now would only produce a misleading failure.

## Verified starting point (from the kernel source, not assumed)

- Initial stack carries `AT_PHDR`, `AT_PHENT`, `AT_PHNUM`, `AT_PAGESZ`,
  `AT_BASE`, `AT_ENTRY`, uid/gid, `AT_SECURE`, `AT_RANDOM`
  (`kernel/process/proc_process.c`), enough for glibc static startup.
- `SYS_ARCH_PRCTL(ARCH_SET_FS)` works (`syscall/syscall_posix.c`) and is the
  intended TCB-base path for a static libc.
- Missing: real `clone`/`execve`, signal delivery and `futex`; signal setup
  calls currently succeed as no-ops. Those are Stage 2 kernel work.
- Existing static-musl ports (`/bin/busybox`, `nano`, `tcc`, `fastfetch`,
  coreutils) remain the supported Linux-ABI binaries; this port is additive.
