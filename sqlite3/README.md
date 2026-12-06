# SQLite3 for NEWOS

SQLite is a small, self-contained SQL database engine. This directory is the
NEWOS port of the `sqlite3` shell: a build recipe and the **checked-in
binary** embedded as `/bin/sqlite3`.

```
ports/sqlite3/
├── sqlite3     static x86_64-linux-musl ET_EXEC (embedded as /bin/sqlite3)
├── LICENSE     public domain dedication (upstream)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://www.sqlite.org/>
- Upstream release: SQLite 3.49.2 amalgamation
- Source: <https://www.sqlite.org/2025/sqlite-amalgamation-3490200.zip>
- License: **Public domain** (`LICENSE`).

## How it runs

`/bin/sqlite3` is a static ELF64 `ET_EXEC` (Linux ABI) that runs through
NEWOS's Linux-compatible `SYSCALL` entry (same model as busybox/nano/git).

## Limitations on NEWOS

- No `fork`/`execve`: `.shell` and other commands that spawn processes will
  not work.
- Database files live in the NEWOS VFS (RAM-backed); persistence depends on
  the underlying filesystem.
- No dynamic extensions.

## Rebuilding

```sh
bash scripts/build-sqlite3.sh        # writes ports/sqlite3/sqlite3
```
