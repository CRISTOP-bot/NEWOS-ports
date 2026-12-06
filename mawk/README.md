# mawk (NEWOS port)

- **Upstream:** https://invisible-island.net/mawk/
- **Version:** 1.3.4-20250131
- **License:** GPL-2.0 (see COPYING in source)
- **Build:** `scripts/build-mawk.sh` (static musl, `x86_64-linux-musl-gcc`)
- **Binary:** `mawk` (ELF x86-64, static, ET_EXEC)
- **In NEWOS:** installed as `/bin/mawk`

## Notes
Runs via the Linux SYSCALL ABI compat layer (static musl, ET_EXEC).
