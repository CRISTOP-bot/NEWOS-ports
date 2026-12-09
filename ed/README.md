# GNU ed for NEWOS

GNU ed is a line-oriented text editor. This directory is the NEWOS port: a
build recipe and the **checked-in binary** embedded as `/bin/ed`.

```
ports/ed/
├── ed          static x86_64-linux-musl ET_EXEC (embedded as /bin/ed)
├── COPYING     GPL-2.0-or-later (upstream)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://www.gnu.org/software/ed/>
- Release: 1.21.1
- Source: <https://ftp.gnu.org/gnu/ed/ed-1.21.1.tar.lz>
- License: **GPL-2.0-or-later** (`COPYING`).

## How it runs

Static musl `ET_EXEC` via NEWOS's Linux-compatible `SYSCALL` entry.

## Limitations

- No `fork`/`execve` for shell escapes that rely on spawning.
- Works on local VFS files.

## Rebuilding

```sh
bash scripts/build-ed.sh        # writes ports/ed/ed
```
