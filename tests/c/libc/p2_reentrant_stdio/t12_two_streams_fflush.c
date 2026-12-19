// FEATURES: libc.stdio.fopen libc.stdio.fputs libc.stdio.fflush libc.stdio.fclose libc.stdio.fread libc.pthread.pthread_create libc.pthread.pthread_join
// Two threads write to two distinct streams, each flushing mid-way.  The
// streams are independent: after the join each file must hold exactly its
// own 100 complete lines in order, before and after the flush point.
// ORACLE: any
// TIMEOUT: 20

#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include "aux/p2rs.h"

#define NLINES 100

struct t12_arg {
    p2rs_slot_t slot;
    FILE *f;
    const char *prefix;
};

static void *t12_worker(void *arg)
{
    struct t12_arg *a = arg;
    for (int i = 0; i < 100; i++) {
        char line[32];
        int n = snprintf(line, sizeof line, "%sN%04d\n", a->prefix, i);
        if (n < 0 || fputs(line, a->f) < 0) {
            a->slot.err = 1;
            return 0;
        }
        if (i == 49 && fflush(a->f) != 0) {
            a->slot.err = 2;
            return 0;
        }
    }
    return 0;
}

static int t12_verify(const char *path, const char *prefix)
{
    FILE *f = fopen(path, "r");
    if (f == NULL)
        return 10;
    char got[32];
    for (int i = 0; i < 100; i++) {
        char want[32];
        snprintf(want, sizeof want, "%sN%04d\n", prefix, i);
        if (fgets(got, sizeof got, f) == NULL || strcmp(got, want) != 0) {
            fclose(f);
            return 11;
        }
    }
    if (fgets(got, sizeof got, f) != NULL) {
        fclose(f);
        return 12;
    }
    fclose(f);
    return 0;
}

int main(void)
{
    pthread_t t[2];
    struct t12_arg args[2] = {
        { {0, 0}, NULL, "A" },
        { {0, 0}, NULL, "B" },
    };
    int rc;

    args[0].f = fopen("t12a.dat", "w");
    args[1].f = fopen("t12b.dat", "w");
    if (args[0].f == NULL || args[1].f == NULL)
        return 1;
    if (pthread_create(&t[0], 0, t12_worker, &args[0]) != 0)
        return 2;
    if (pthread_create(&t[1], 0, t12_worker, &args[1]) != 0)
        return 3;
    if (pthread_join(t[0], 0) != 0)
        return 4;
    if (pthread_join(t[1], 0) != 0)
        return 5;
    if (args[0].slot.err != 0)
        return P2RS_ENC(0, args[0].slot.err);
    if (args[1].slot.err != 0)
        return P2RS_ENC(1, args[1].slot.err);
    if (fclose(args[0].f) != 0 || fclose(args[1].f) != 0)
        return 6;

    rc = t12_verify("t12a.dat", "A");
    if (rc != 0)
        return rc;
    rc = t12_verify("t12b.dat", "B");
    if (rc != 0)
        return rc;
    remove("t12a.dat");
    remove("t12b.dat");
    return 0;
}
