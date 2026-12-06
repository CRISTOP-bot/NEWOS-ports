# mksh for NEWOS

MirBSD Korn Shell (`mksh`). NEWOS port: static musl ET_EXEC embedded as `/bin/mksh`.

- Upstream: <http://www.mirbsd.org/mksh.htm>
- Release: R59c
- Source: <http://www.mirbsd.org/MirOS/dist/mir/mksh/mksh-R59c.tgz>
- License: MirOS (see upstream)
- Build: `bash scripts/build-mksh.sh`

Runs via NEWOS Linux SYSCALL entry. Limitations: no fork/exec means command
execution/job control are heavily limited.
