# zstd (NEWOS port)

- **Upstream:** https://github.com/facebook/zstd
- **Version:** 1.5.7
- **License:** BSD + GPLv2 dual (see LICENSE)
- **Build:** `scripts/build-zstd.sh` (static musl, `x86_64-linux-musl-gcc`)
- **Binary:** `zstd` (ELF x86-64, static, ET_EXEC)
- **In NEWOS:** installed as `/bin/zstd`

## Notes
Runs via the Linux SYSCALL ABI compat layer (static musl, ET_EXEC).
