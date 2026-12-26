// FEATURES: libc.stdio.tmpnam libc.stdio.L_tmpnam
// MODE: run
// EXIT: 0
// tmpnam must not leak one descriptor per call: with only a few descriptors
// left, 30 calls still leave one for fopen.
#include <stdio.h>
#include <string.h>

#if defined(__GLIBC__)
#include <sys/resource.h>
static int lower_nofile(void) {
    struct rlimit rl;
    if (getrlimit(RLIMIT_NOFILE, &rl) != 0)
        return -1;
    if (rl.rlim_cur > 32) {
        rl.rlim_cur = 32;
        if (setrlimit(RLIMIT_NOFILE, &rl) != 0)
            return -1;
    }
    return 0;
}
#else
/* our libc has no <sys/resource.h>; prlimit64(0, RLIMIT_NOFILE, ...) is a
 * raw x86_64 syscall (302), RLIMIT_NOFILE = 7, struct = two uint64. */
static long __syscall4(long, long, long, long, long);
static long __syscall_ret(long);

static int lower_nofile(void) {
    unsigned long old[2] = {0, 0}, neu[2];
    if (__syscall_ret(__syscall4(302, 0, 7, 0, (long)old)) != 0)
        return -1;
    if (old[0] > 32) {
        neu[0] = 32;
        neu[1] = old[1];
        if (__syscall_ret(__syscall4(302, 0, 7, (long)neu, 0)) != 0)
            return -1;
    }
    return 0;
}
#endif

int main(void) {
    FILE *keep[64];
    int nkeep = 0, i;
    char name[L_tmpnam + 1];
    char *n;
    FILE *probe;

    if (lower_nofile() != 0) return 90;
    /* fill the descriptor table: every further open must fail */
    for (;;) {
        FILE *f = fopen("/dev/null", "r");
        if (!f)
            break;
        if (nkeep < 64)
            keep[nkeep++] = f;
        else {
            fclose(f);
            break;
        }
    }
    /* free a few descriptors: enough for 30 tmpnam calls to leak through */
    while (nkeep > 10)
        fclose(keep[--nkeep]);
    for (i = 0; i < 30; i++) {
        n = tmpnam(name);
        if (!n) return 1;
        if (n != name) return 2;
    }
    probe = fopen("/dev/null", "w");
    if (!probe) return 3;
    fclose(probe);
    while (nkeep > 0)
        fclose(keep[--nkeep]);
    return 0;
}
