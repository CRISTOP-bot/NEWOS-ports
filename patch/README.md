# GNU patch for NEWOS

GNU patch applies diff files. This directory is the NEWOS port: a build
recipe and the **checked-in binary** embedded as `/bin/patch`.

```
ports/patch/
├── patch       static x86_64-linux-musl ET_EXEC (embedded as /bin/patch)
├── COPYING     GPL-3.0-or-later (upstream)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://www.gnu.org/software/patch/>
- Release: 2.7.6
- Source: <https://ftp.gnu.org/gnu/patch/patch-2.7.6.tar.xz>
- License: **GPL-3.0-or-later** (`COPYING`).

## How it runs

Static musl `ET_EXEC` via NEWOS's Linux-compatible `SYSCALL` entry.

## Limitations

- No `fork`/`execve` for ed-style diffs or shell features.
- Works on local VFS files.

## Rebuilding

```sh
bash scripts/build-patch.sh        # writes ports/patch/patch
```
