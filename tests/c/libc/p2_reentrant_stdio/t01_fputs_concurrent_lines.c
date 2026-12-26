// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fclose libc.stdio.fread libc.pthread.pthread_create libc.pthread.pthread_join
// Four threads fputs whole lines to one FILE.  Each fputs holds the stream
// lock for the whole line, so every line must land complete and uninterleaved
// and the total must be exact.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

#define NLINES 250
#define NTHREADS 4

static FILE *g_f;

static void *worker(void *arg)
{
    p2rs_slot_t *s = arg;
    for (int i = 0; i < NLINES; i++) {
        char line[32];
        int n = snprintf(line, sizeof line, "T%dN%04d\n", s->idx, i);
        if (n < 0 || fputs(line, g_f) == EOF) {
            s->err = 1;
            return 0;
        }
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    p2rs_slot_t slots[NTHREADS];
    char buf[NLINES * NTHREADS * 8 + 1];
    size_t len;
    int count[NTHREADS] = {0};
    int rc;

    g_f = fopen("t01.dat", "w");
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

    g_f = fopen("t01.dat", "r");
    if (g_f == NULL)
        return 3;
    len = fread(buf, 1, sizeof buf - 1, g_f);
    fclose(g_f);
    remove("t01.dat");
    if (len != (size_t)(NLINES * NTHREADS * 8))
        return 4;
    buf[len] = '\0';
    for (int i = 0; i < NLINES * NTHREADS; i++) {
        const char *l = buf + i * 8;
        int tid;
        if (l[0] != 'T' || l[2] != 'N' || l[7] != '\n')
            return 5;
        if (l[1] < '0' || l[1] > '0' + NTHREADS - 1)
            return 6;
        for (int k = 3; k < 7; k++)
            if (l[k] < '0' || l[k] > '9')
                return 7;
        tid = l[1] - '0';
        if (count[tid] >= NLINES)
            return 8;
        count[tid]++;
    }
    for (int i = 0; i < NTHREADS; i++)
        if (count[i] != NLINES)
            return 9;
    return 0;
}
