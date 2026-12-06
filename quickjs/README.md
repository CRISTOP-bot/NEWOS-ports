# QuickJS for NEWOS

QuickJS is a small, embeddable JavaScript engine. This directory is the
NEWOS port of the `qjs` CLI: a build recipe and the **checked-in binary**
embedded as `/bin/qjs`.

```
ports/quickjs/
├── qjs         static x86_64-linux-musl ET_EXEC (embedded as /bin/qjs)
├── LICENSE     MIT license (upstream)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://bellard.org/quickjs/>
- Release: quickjs-2024-01-13
- Source: <https://bellard.org/quickjs/quickjs-2024-01-13.tar.xz>
- License: **MIT** (`LICENSE`).

## How it runs

`/bin/qjs` is a static ELF64 `ET_EXEC` (Linux ABI) that runs through NEWOS's
Linux-compatible `SYSCALL` entry (same model as busybox/nano/git).

## Limitations on NEWOS

- No `fork`/`execve`: `os.exec()`/popen-style features will not work.
- No networking (no socket ABI).
- REPL and script evaluation work for local files.

## Rebuilding

```sh
bash scripts/build-quickjs.sh        # writes ports/quickjs/qjs
```
