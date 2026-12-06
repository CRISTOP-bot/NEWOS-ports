# NASM for NEWOS

NASM (Netwide Assembler) is an x86 assembler. This directory is the NEWOS
port: a build recipe and the **checked-in binary** embedded as `/bin/nasm`.

```
ports/nasm/
├── nasm        static x86_64-linux-musl ET_EXEC (embedded as /bin/nasm)
├── LICENSE     BSD-2-Clause (upstream)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://www.nasm.us/>
- Release: 2.16.03
- Source: <https://www.nasm.us/pub/nasm/releasebuilds/2.16.03/nasm-2.16.03.tar.xz>
- License: **BSD-2-Clause** (`LICENSE`).

## How it runs

Static musl `ET_EXEC` via NEWOS's Linux-compatible `SYSCALL` entry.

## Limitations on NEWOS

- No `fork`/`execve`; runs as a single process (fine for an assembler).
- Output goes to files in the VFS.

## Rebuilding

```sh
bash scripts/build-nasm.sh        # writes ports/nasm/nasm
```
