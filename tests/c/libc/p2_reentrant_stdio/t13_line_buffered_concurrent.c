// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.setvbuf libc.stdio.fclose libc.stdio.fread libc.pthread.pthread_create libc.pthread.pthread_join
// Line-buffered stream under concurrency: setvbuf(_IOLBF) then four threads
// fputs whole lines.  Each line ends in '\n', so every fputs is flushed as
// one unit while the stream lock is held; lines must never interleave.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

#define NLINES 100
#define NTHREADS 4

static FILE *g_f;

static void *worker(void *arg)
{
    p2rs_slot_t *s = arg;
    for (int i = 0; i < NLINES; i++) {
        char line[32];
        int n = snprintf(line, sizeof line, "T%dN%04d\n", s->idx, i);
        if (n < 0 || fputs(line, g_f) < 0) {
            s->err = 1;
            return NULL;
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
    g_f = fopen("t13.dat", "w");
    if (g_f == NULL)
        return 1;
    if (setvbuf(g_f, NULL, _IOLBF, 0) != 0)
        return 2;
    rc = p2rs_spawn(t, worker, slots, NTHREADS);
    if (rc != 0)
        return rc;
    rc = p2rs_join(t, slots, NTHREADS);
    if (rc != 0)
        return rc;
    if (fclose(g_f) != 0)
        return 3;

    g_f = fopen("t13.dat", "r");
    if (g_f == NULL)
        return 4;
    while (fgets(buf, sizeof buf, g_f) != NULL) {
        if (strlen(buf) != 8 || buf[0] != 'T' || buf[2] != 'N' || buf[7] != '\n')
            return 5;
        if (buf[1] < '0' || buf[1] >= '0' + NTHREADS)
            return 6;
        count[buf[1] - '0']++;
        lines++;
    }
    fclose(g_f);
    remove("t13.dat");
    if (lines != NTHREADS * NLINES)
        return 7;
    for (int i = 0; i < NTHREADS; i++)
        if (count[i] != NLINES)
            return 8;
    return 0;
}
