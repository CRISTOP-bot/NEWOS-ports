# dos2unix for NEWOS

dos2unix converts text file line endings between DOS/Unix formats. This
directory is the NEWOS port: a build recipe and the **checked-in binary**
embedded as `/bin/dos2unix`.

```
ports/dos2unix/
├── dos2unix    static x86_64-linux-musl ET_EXEC (embedded as /bin/dos2unix)
├── COPYING.txt BSD-2-Clause license (upstream)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://waterlan.home.xs4all.nl/dos2unix.html>
- Source: <https://waterlan.home.xs4all.nl/dos2unix/dos2unix-7.5.2.tar.gz>
- License: **BSD-2-Clause** (`COPYING.txt`).

## Limitations on NEWOS

- Runs as a simple filter/converter on local files in the VFS.
- No locale/NLS support (built minimal).

## Rebuilding

```sh
bash scripts/build-dos2unix.sh        # writes ports/dos2unix/dos2unix
```
