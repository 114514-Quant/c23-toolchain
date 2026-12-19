// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fclose libc.stdio.fread libc.stdio_posix.flockfile libc.stdio_posix.funlockfile libc.pthread.pthread_create libc.pthread.pthread_join
// Two threads each emit 200 groups of two fputs calls wrapped in
// flockfile/funlockfile.  The lock makes each group atomic, so the file must
// contain exactly 400 complete "AAAABBBB" lines in some order.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

#define NGROUPS 200
#define NTHREADS 2

static FILE *g_f;

static void *worker(void *arg)
{
    p2rs_slot_t *s = arg;
    for (int i = 0; i < NGROUPS; i++) {
        flockfile(g_f);
        if (fputs("AAAA", g_f) < 0 || fputs("BBBB\n", g_f) < 0) {
            funlockfile(g_f);
            s->err = 1;
            return 0;
        }
        funlockfile(g_f);
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    p2rs_slot_t slots[NTHREADS];
    char buf[NGROUPS * NTHREADS * 9 + 1];
    size_t got;
    int rc;

    g_f = fopen("t03.dat", "w");
    if (g_f == NULL)
        return 1;
    rc = p2rs_spawn(t, worker, slots, NTHREADS);
    if (rc != 0)
        return rc;
    rc = p2rs_join(t, slots, NTHREADS);
    if (rc != 0)
        return rc;
    if (fclose(g_f) != 0)
        return 2;

    g_f = fopen("t03.dat", "r");
    if (g_f == NULL)
        return 3;
    got = fread(buf, 1, sizeof buf - 1, g_f);
    fclose(g_f);
    remove("t03.dat");
    if (got != (size_t)(NGROUPS * NTHREADS * 9))
        return 4;
    buf[got] = '\0';
    for (int i = 0; i < NGROUPS * NTHREADS; i++) {
        const char *l = buf + i * 9;
        if (memcmp(l, "AAAABBBB\n", 9) != 0)
            return 5;
    }
    return 0;
}
