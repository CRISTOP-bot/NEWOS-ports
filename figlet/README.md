# FIGlet for NEWOS

FIGlet prints large text banners. This directory is the NEWOS port: a build
recipe and the **checked-in binary** embedded as `/bin/figlet`.

```
ports/figlet/
├── figlet      static x86_64-linux-musl ET_EXEC (embedded as /bin/figlet)
├── LICENSE     BSD-3-Clause (upstream)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <http://www.figlet.org/>
- Release: 2.2.5
- Source: <http://ftp.figlet.org/pub/figlet/program/unix/figlet-2.2.5.tar.gz>
- License: **BSD-3-Clause** (`LICENSE`).

## How it runs

Static musl `ET_EXEC` via NEWOS's Linux-compatible `SYSCALL` entry.

## Limitations

- Font files must be present in the VFS; without them figlet falls back to
  built-in/default behavior depending on build.
- No `fork`/`execve`.

## Rebuilding

```sh
bash scripts/build-figlet.sh        # writes ports/figlet/figlet
```
