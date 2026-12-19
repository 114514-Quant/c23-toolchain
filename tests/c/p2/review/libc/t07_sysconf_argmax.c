/* t07_sysconf_argmax.c — PH2-REV-LIBC defect repro (PH2-POSIX-UNISTD).
 *
 * glibc's sysconf(_SC_ARG_MAX) reports the kernel's runtime limit, which is
 * derived from the stack rlimit (stack/4; 2097152 with the default 8 MiB
 * stack, always well above the historical 131072).  Current libc
 * (libc/src/posix/unistd/unistd_proc.c) hardcodes 131072, which understates
 * the real limit and breaks exec-argument-size logic.
 *
 * _SC_ARG_MAX is 0 in glibc <bits/confname.h> and 1 in this project's
 * <unistd.h>; the compiler macro picks the right value per libc.
 */
// FEATURES: libc.unistd.sysconf
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern long sysconf(int);

#ifdef __c23cc__
#define RV_SC_ARG_MAX 1 /* project <unistd.h> */
#else
#define RV_SC_ARG_MAX 0 /* glibc <bits/confname.h> */
#endif

int main(void) {
    long v = sysconf(RV_SC_ARG_MAX);
    if (v < 0)
        return 2;
    /* glibc: 2097152 (8 MiB stack / 4); project: 131072 */
    if (v <= 131072)
        return 1;
    return 0;
}
