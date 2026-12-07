# bc (NEWOS port)

- **Upstream:** https://www.gnu.org/software/bc/
- **Version:** 1.07.1
- **License:** GPL-2.0+ (see COPYING)
- **Build:** `scripts/build-bc.sh` (static musl, `x86_64-linux-musl-gcc`)
- **Binary:** `bc` (ELF x86-64, static, ET_EXEC)
- **In NEWOS:** installed as `/bin/bc`

## Notes
Runs via the Linux SYSCALL ABI compat layer (static musl, ET_EXEC).
Build script includes a workaround for cross-build libmath.h generation (ed dependency).
