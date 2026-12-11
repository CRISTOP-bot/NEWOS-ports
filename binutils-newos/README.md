# GNU binutils for NEWOS

Static musl x86_64 `ET_EXEC` builds of GNU Binutils 2.44 tools, running
natively on NEWOS through the Linux-compatible SYSCALL entry. This is the
working area of the fork: <https://github.com/CRISTOP-bot/binutils-newos>
(fork of the `mstorsjo/binutils-gdb` mirror).

```
ports/binutils-newos/
├── as ld ar nm objcopy objdump readelf size strip ranlib strings addr2line
├── COPYING / COPYING3   GPLv3 (upstream, verbatim)
└── README.md
```

## Build

```sh
bash scripts/build-zlib.sh          # dependency first
bash scripts/build-binutils-newos.sh
```

The recipe cross-compiles with the musl cross compiler
(`--host=x86_64-linux-musl --target=x86_64-elf`, gdb/sim/gprofng/gold/NLS
disabled, static zlib). libtool strips `-static` from link lines, so the
script compiles through a tiny gcc wrapper that appends it. GDB is
intentionally out of scope for the on-board image.

## Limits (honest scope)

- Objects are handled through the kernel's anonymous-mmap-only VFS: BFD
  falls back to read-based access for files; very large archives may be
  slow but correct.
- `ld` produces `x86_64-elf` executables; running them on NEWOS uses the
  Linux-numbered syscall entry (`exit` = 60 is shared with NEWOS).
- No `/usr/share` BFD target descriptions are shipped; defaults for the
  single x86_64-elf target are compiled in.
