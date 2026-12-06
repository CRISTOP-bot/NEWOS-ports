# Lua for NEWOS

Lua is a small, embeddable scripting language. This directory is the NEWOS
port: a build recipe and the **checked-in binary** embedded as `/bin/lua`.

```
ports/lua/
├── lua         static x86_64-linux-musl ET_EXEC (embedded as /bin/lua)
├── LICENSE     MIT license (upstream license, kept verbatim)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://www.lua.org/>
- Upstream release: Lua 5.4.7
- Source tarball: <https://www.lua.org/ftp/lua-5.4.7.tar.gz>
- License: **MIT** (`LICENSE`).

## How it runs

`/bin/lua` is a static ELF64 `ET_EXEC` (Linux ABI) that runs through NEWOS's
Linux-compatible `SYSCALL` entry, the same path used by `/bin/busybox`,
`/bin/nano` and `/bin/git`. It is an opaque data blob to the kernel: the
`lua.bin.o` object is linked into the kernel image, and initramfs installs it
as `/bin/lua`.

## Limitations on NEWOS

- No `fork`/`execve`: `os.execute()` / `io.popen()` will not work.
- No full `/dev/random` or OS entropy guarantees beyond what NEWOS provides.
- Interactive REPL works over the console; script execution works for files in
  the VFS.

## Rebuilding

```sh
bash scripts/build-lua.sh            # writes ports/lua/lua
```
