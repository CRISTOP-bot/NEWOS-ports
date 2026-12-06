# Git for NEWOS

Git is the distributed version control system. This directory is the NEWOS
port: a build recipe and the **checked-in binary** embedded as `/bin/git`.

```
ports/git/
├── git         static x86_64-linux-musl ET_EXEC (embedded as /bin/git)
├── COPYING     GPL-2.0 (upstream license, kept verbatim)
├── SHA256SUMS  digest of the embedded binary
└── README.md
```

## Provenance

- Upstream: <https://git-scm.com/>
- Upstream release: Git 2.49.0 (tag `v2.49.0`)
- Source tarball: <https://mirrors.edge.kernel.org/pub/software/scm/git/git-2.49.0.tar.xz>
- License: **GPL-2.0-only** (`COPYING`); the NEWOS port keeps the same
  license. Distribution of the binary is accompanied by this README, the
  upstream source URL above, and the build recipe in `scripts/build-git.sh`
  (GPL section 3 source offer).

## How it runs

`/bin/git` is a static ELF64 `ET_EXEC` (Linux ABI) that runs through NEWOS's
Linux-compatible `SYSCALL` entry, the same path used by `/bin/busybox`,
`/bin/nano` and `/bin/tcc`. It is an opaque data blob to the kernel: the
`git.bin.o` object is linked into the kernel image, and initramfs installs it
as `/bin/git`.

The binary is built as a monolithic static musl binary with most optional
features disabled (no curl/OpenSSL/gettext/perl/python/tcltk), so it has no
shared-library or interpreter dependencies at runtime.

## Limitations on NEWOS

Git is heavily built around `fork`/`execve` for subcommands, pager/editor
invocation, hooks, and transport helpers. NEWOS does not implement
`fork`/`execve`, and it has no IP network stack / socket ABI, so the port is
**severely limited** in practice:

- Network transports (`git clone/fetch/push/pull` over https/ssh/git://) do
  not work (no sockets, no curl, no ssh).
- Operations that shell out (pager, editor, hooks, external diff/merge tools,
  `git am` applying with `applypatch-msg` hooks, aliases to external commands)
  do not work.
- Plumbing commands that run entirely in-process may work on a local on-disk
  repository when the required syscalls are present, but this is not broadly
  validated.
- No `fork`/`execve` means even many common porcelain commands that spawn
  helpers may fail.

This port is therefore an **experimental, local-only** binary. It is useful
as a starting point for syscall/feature coverage work, not as a fully working
VCS on NEWOS today.

## Rebuilding

```sh
bash scripts/build-git.sh            # writes ports/git/git
```

Requires a musl cross compiler (set `MUSL_CROSS`, or unpack
`x86_64-linux-musl-cross` under `ports/build/`) and the git source tarball in
`ports/distfiles/` (downloaded automatically on first build).
