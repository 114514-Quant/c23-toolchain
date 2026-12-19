// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fclose libc.stdio.fgets libc.stdio.fseek libc.stdio.ftell libc.pthread.pthread_create libc.pthread.pthread_join
// Three threads write 100 lines each to one stream; after joining them the
// main thread appends one more line, closes, reopens and verifies the whole
// file: 301 lines, all complete, with the appended line last.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

#define NLINES 100
#define NTHREADS 3

static FILE *g_f;

static void *worker(void *arg)
{
    p2rs_slot_t *s = arg;
    for (int i = 0; i < NLINES; i++) {
        char line[32];
        int n = snprintf(line, sizeof line, "T%dN%04d\n", s->idx, i);
        if (n < 0 || fputs(line, g_f) < 0) {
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
    char buf[16];
    int count[NTHREADS];
    int rc, appended = 0;

    memset(count, 0, sizeof count);
    g_f = fopen("t10.dat", "w");
    if (g_f == NULL)
        return 1;
    rc = p2rs_spawn(t, worker, slots, NTHREADS);
    if (rc != 0)
        return rc;
    rc = p2rs_join(t, slots, NTHREADS);
    if (rc != 0)
        return rc;
    if (fputs("after\n", g_f) < 0)
        return 2;
    if (fclose(g_f) != 0)
        return 3;

    g_f = fopen("t10.dat", "r");
    if (g_f == NULL)
        return 4;
    while (fgets(buf, sizeof buf, g_f) != NULL) {
        if (strcmp(buf, "after\n") == 0) {
            appended++;
            continue;
        }
        if (strlen(buf) != 8 || buf[0] != 'T' || buf[2] != 'N' || buf[7] != '\n')
            return 5;
        if (buf[1] < '0' || buf[1] >= '0' + NTHREADS)
            return 6;
        count[buf[1] - '0']++;
    }
    if (ftell(g_f) < 0)
        return 7;
    if (fseek(g_f, 0, SEEK_SET) != 0)
        return 8;
    if (fgets(buf, sizeof buf, g_f) == NULL)
        return 9;
    if (fclose(g_f) != 0)
        return 10;
    remove("t10.dat");
    for (int i = 0; i < NTHREADS; i++)
        if (count[i] != NLINES)
            return 11;
    if (appended != 1)
        return 12;
    return 0;
}
