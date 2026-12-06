# xz (NEWOS port)

- **Upstream:** https://tukaani.org/xz/
- **Version:** 5.4.6
- **License:** public domain / permissive (see COPYING)
- **Build:** `scripts/build-xz.sh` (static musl, `x86_64-linux-musl-gcc`)
- **Binary:** `xz` (ELF x86-64, static, ET_EXEC)
- **In NEWOS:** installed as `/bin/xz`

## Notes
Runs via the Linux SYSCALL ABI compat layer (static musl, ET_EXEC).
