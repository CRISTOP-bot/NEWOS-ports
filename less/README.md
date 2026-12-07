# less (NEWOS port)

- **Upstream:** https://www.greenwoodsoftware.com/less/
- **Version:** 668
- **License:** GPL-3.0+ (see COPYING)
- **Build:** `scripts/build-less.sh` (static musl + static ncursesw, `x86_64-linux-musl-gcc`)
- **Binary:** `less` (ELF x86-64, static, ET_EXEC)
- **In NEWOS:** installed as `/bin/less`

## Notes
Runs via the Linux SYSCALL ABI compat layer (static musl, ET_EXEC).
