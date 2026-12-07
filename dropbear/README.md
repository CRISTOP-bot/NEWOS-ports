# Dropbear SSH for NEWOS

Static musl x86_64 `dropbearmulti` (ET_EXEC) providing SSH client/tools.

- Upstream: https://matt.ucc.asn.au/dropbear/dropbear.html
- Version: 2024.86
- License: MIT-style (see upstream LICENSE)
- Binaries (multi-call): `dbclient` (`ssh`), `scp`, `dropbearkey`

Built with `scripts/build-dropbear.sh`.

Notes: runs through NEWOS Linux-compat syscall layer. Requires the kernel
socket syscall compat (minimal) for network connections.
