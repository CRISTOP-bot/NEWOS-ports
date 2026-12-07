# gzip (NEWOS port)

- **Upstream:** https://www.gnu.org/software/gzip/
- **Version:** 1.13
- **License:** GPL-3.0+
- **Build:** `scripts/build-gzip.sh` (static musl, `x86_64-linux-musl-gcc`)
- **Binary:** `gzip` (ELF x86-64, static, ET_EXEC)
- **In NEWOS:** installed as `/bin/gzip`

## Notes
Runs via the Linux SYSCALL ABI compat layer (static musl, ET_EXEC).
