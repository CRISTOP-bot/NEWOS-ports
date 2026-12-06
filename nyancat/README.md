# nyancat for NEWOS

nyancat renders the classic nyancat animation in the terminal. This directory
is the NEWOS port: a build recipe and the **checked-in binary** embedded as
`/bin/nyancat`.

```
ports/nyancat/
├── nyancat     static x86_64-linux-musl ET_EXEC (embedded as /bin/nyancat)
├── LICENSE     NCSA license (upstream)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://github.com/klange/nyancat>
- License: **NCSA** (`LICENSE`).

## How it runs

Static musl `ET_EXEC` via NEWOS's Linux-compatible `SYSCALL` entry.

## Rebuilding

```sh
bash scripts/build-nyancat.sh        # writes ports/nyancat/nyancat
```
