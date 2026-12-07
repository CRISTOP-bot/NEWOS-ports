# diffutils (NEWOS port)

- **Upstream:** https://www.gnu.org/software/diffutils/
- **Version:** 3.10
- **License:** GPL-3.0+
- **Build:** `scripts/build-diffutils.sh` (static musl, `x86_64-linux-musl-gcc`)
- **Binary:** `diff` (ELF x86-64, static, ET_EXEC)
- **In NEWOS:** installed as `/bin/diff`

## Notes
Runs via the Linux SYSCALL ABI compat layer (static musl, ET_EXEC).
