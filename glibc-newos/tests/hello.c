/* Static glibc smoke program for the NEWOS sysdeps port.
 * It exercises the startup path a static ELF uses on NEWOS: crt1 ->
 * __libc_start_main -> TLS setup via arch_prctl(ARCH_SET_FS), argv/auxv,
 * stdio through SYS_WRITE, and exit_group. */
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    char line[128];

    snprintf(line, sizeof(line), "glibc: argc=%d argv0=%s\n",
             argc, argc > 0 ? argv[0] : "(none)");
    fputs(line, stdout);
    return strcmp(argv[0], "glibc-hello") == 0 ? 0 : 1;
}
