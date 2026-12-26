// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fclose libc.stdio_posix.getc_unlocked libc.stdio_posix.putc_unlocked libc.pthread.pthread_create libc.pthread.pthread_join
// Two writer threads each fill their own stream with putc_unlocked lines;
// after the join, two readers (main and a child) verify each file with a
// getc_unlocked loop.  Unlocked fast paths on distinct streams stay
// independent, and every byte must come back in order.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

#define NLINES 100
#define LINELEN 8      /* "W0N0000\n" */

static FILE *g_fa, *g_fb;

static void *writer_a(void *arg)
{
    p2rs_slot_t *s = arg;
    for (int i = 0; i < NLINES; i++) {
        char line[LINELEN + 1];
        int n = snprintf(line, sizeof line, "W0N%04d\n", i);
        if (n != LINELEN || fputs(line, g_fa) < 0) {
            s->err = 1;
            return 0;
        }
    }
    return 0;
}

static void *writer_b(void *arg)
{
    p2rs_slot_t *s = arg;
    for (int i = 0; i < NLINES; i++) {
        char line[LINELEN + 1];
        int n = snprintf(line, sizeof line, "W1N%04d\n", i);
        if (n != LINELEN || fputs(line, g_fb) < 0) {
            s->err = 1;
            return 0;
        }
    }
    return 0;
}

/* Verify one file byte by byte with getc_unlocked; expects prefix p and
 * NLINES lines of "pN%04d\n". */
static int verify(const char *path, const char *p)
{
    FILE *f = fopen(path, "r");
    if (f == NULL)
        return 10;
    for (int i = 0; i < NLINES; i++) {
        char want[LINELEN + 1];
        snprintf(want, sizeof want, "%sN%04d\n", p, i);
        for (int k = 0; k < LINELEN; k++) {
            int c = getc_unlocked(f);
            if (c != (unsigned char)want[k]) {
                fclose(f);
                return 11 + i % 10;
            }
        }
    }
    if (getc_unlocked(f) != EOF) {
        fclose(f);
        return 12;
    }
    fclose(f);
    return 0;
}

static void *reader_child(void *arg)
{
    p2rs_slot_t *s = arg;
    s->err = verify("t06b.dat", "W1");
    return 0;
}

int main(void)
{
    pthread_t tw[2], tr;
    p2rs_slot_t wslots[2] = { { 0, 0 }, { 1, 0 } }, rslot;   /* writers only set .err on failure */
    void *writers[2] = { writer_a, writer_b };
    int rc;

    g_fa = fopen("t06a.dat", "w");
    g_fb = fopen("t06b.dat", "w");
    if (g_fa == NULL || g_fb == NULL)
        return 1;

    if (pthread_create(&tw[0], 0, writers[0], &wslots[0]) != 0)
        return 2;
    if (pthread_create(&tw[1], 0, writers[1], &wslots[1]) != 0)
        return 3;
    if (pthread_join(tw[0], 0) != 0)
        return 4;
    if (pthread_join(tw[1], 0) != 0)
        return 5;
    if (wslots[0].err != 0)
        return P2RS_ENC(0, wslots[0].err);
    if (wslots[1].err != 0)
        return P2RS_ENC(1, wslots[1].err);
    if (fclose(g_fa) != 0 || fclose(g_fb) != 0)
        return 6;

    rslot.idx = 0;
    rslot.err = 0;
    if (pthread_create(&tr, 0, reader_child, &rslot) != 0)
        return 7;

    rc = verify("t06a.dat", "W0");
    if (pthread_join(tr, 0) != 0)
        return 8;
    if (rslot.err != 0)
        return rslot.err;
    if (rc != 0)
        return rc;

    remove("t06a.dat");
    remove("t06b.dat");
    return 0;
}
