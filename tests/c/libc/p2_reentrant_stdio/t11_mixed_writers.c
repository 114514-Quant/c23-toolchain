// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fprintf libc.stdio.fclose libc.stdio.fread libc.pthread.pthread_create libc.pthread.pthread_join
// Mixed writers: two threads emit lines with fputs, two with a single-%s
// fprintf.  Every emit is one chunk under the stream lock, so all 1000 lines
// must land complete and uninterleaved with an exact per-writer count.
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
    for (int i = 0; i < 100; i++) {
        char line[32];
        int n = snprintf(line, sizeof line, "T%dN%04d\n", s->idx, i);
        if (n < 0) {
            s->err = 1;
            return 0;
        }
        if (s->idx % 2 == 0) {
            if (fputs(line, g_f) < 0) {
                s->err = 2;
                return 0;
            }
        } else {
            if (fprintf(g_f, "%s", line) != n) {
                s->err = 3;
                return 0;
            }
        }
    }
    return 0;
}

int main(void)
{
    pthread_t t[NTHREADS];
    p2rs_slot_t slots[NTHREADS];
    char buf[16];
    int count[NTHREADS];
    int rc, lines = 0;

    memset(count, 0, sizeof count);
    g_f = fopen("t11.dat", "w");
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

    g_f = fopen("t11.dat", "r");
    if (g_f == NULL)
        return 3;
    while (fgets(buf, sizeof buf, g_f) != NULL) {
        if (strlen(buf) != 8 || buf[0] != 'T' || buf[2] != 'N' || buf[7] != '\n')
            return 4;
        if (buf[1] < '0' || buf[1] >= '0' + NTHREADS)
            return 5;
        count[buf[1] - '0']++;
        lines++;
    }
    fclose(g_f);
    remove("t11.dat");
    if (lines != NTHREADS * 100)
        return 6;
    for (int i = 0; i < NTHREADS; i++)
        if (count[i] != 100)
            return 7;
    return 0;
}
