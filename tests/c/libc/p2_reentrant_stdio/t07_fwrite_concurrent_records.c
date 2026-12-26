// FEATURES: libc.stdio.fopen libc.stdio.fwrite libc.stdio.fclose libc.stdio.fread libc.pthread.pthread_create libc.pthread.pthread_join
// Four threads fwrite fixed-size 16-byte records to one stream.  Each fwrite
// holds the stream lock for the whole record, so every record must land
// complete and the total must be exact.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

#define NREC 200
#define RECLEN 16
#define NTHREADS 4

static FILE *g_f;

static void *worker(void *arg)
{
    p2rs_slot_t *s = arg;
    for (int i = 0; i < NREC; i++) {
        char rec[32];   /* 16 content chars + NUL: RECLEN would truncate */
        int n = snprintf(rec, sizeof rec, "R%02d%013d", s->idx, i);
        if (n != RECLEN || fwrite(rec, 1, RECLEN, g_f) != RECLEN) {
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
    char buf[NREC * NTHREADS * RECLEN];
    size_t got;
    int seen[NTHREADS];
    int rc;

    memset(seen, 0, sizeof seen);
    g_f = fopen("t07.dat", "w");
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

    g_f = fopen("t07.dat", "r");
    if (g_f == NULL)
        return 3;
    got = fread(buf, 1, sizeof buf, g_f);
    fclose(g_f);
    remove("t07.dat");
    if (got != sizeof buf)
        return 4;

    for (int i = 0; i < NREC * NTHREADS; i++) {
        char *rec = buf + i * RECLEN;
        int tid;
        if (rec[0] != 'R' || rec[3] < '0' || rec[3] > '9')
            return 5;
        tid = (rec[1] - '0') * 10 + (rec[2] - '0');
        if (tid < 0 || tid >= NTHREADS)
            return 6;
        for (int k = 4; k < RECLEN; k++)
            if (rec[k] < '0' || rec[k] > '9')
                return 7;
        if (seen[tid] >= NREC)
            return 8;
        seen[tid]++;
    }
    for (int i = 0; i < NTHREADS; i++)
        if (seen[i] != NREC)
            return 9;
    return 0;
}
