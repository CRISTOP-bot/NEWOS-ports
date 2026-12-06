# lz4 (NEWOS port)

- **Upstream:** https://github.com/lz4/lz4
- **Version:** 1.10.0
- **License:** BSD 2-Clause (programs) / BSD 2-Clause + GPLv2 (repo); see LICENSE
- **Build:** `scripts/build-lz4.sh` (static musl, `x86_64-linux-musl-gcc`)
- **Binary:** `lz4` (ELF x86-64, static, ET_EXEC)
- **In NEWOS:** installed as `/bin/lz4`

## Notes
Runs via the Linux SYSCALL ABI compat layer (static musl, ET_EXEC).
No fork/exec; runs as a standalone process.
