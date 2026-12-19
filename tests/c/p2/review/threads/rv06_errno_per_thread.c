// FEATURES: libc.pthread.pthread_create libc.pthread.pthread_join
/* rv06 — PH2-LIBC-REENTRANT gap: errno is not thread-local.
 *
 * libc/src/errno/errno.c defines `int errno;` as a plain global, so one
 * thread's failing call clobbers another thread's errno.  glibc keeps errno
 * per-thread (C23 §7.5p3 requires errno to be "the identifier of a
 * thread-local object" when <errno.h> is included in a multithreaded program).
 *
 * The test reads errno only through perror()/strerror() so the same source is
 * valid against glibc (where errno is a macro over __errno_location()) and
 * against c23cc (where it is a plain extern int).  All comparisons are between
 * messages produced by the same libc, so no strerror text is assumed.
 *
 * Sequence: main fails fopen (ENOENT), then the child fails strtol (ERANGE).
 * glibc: main's errno is still ENOENT afterwards.  c23cc: the child's ERANGE
 * clobbered the shared global, so main's message changes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned long pthread_t;
extern int pthread_create(pthread_t *, const void *, void *(*)(void *), void *);
extern int pthread_join(pthread_t, void **);

static char msg_main[128], msg_child[128];
static volatile int main_ack;

static void cap(char *buf)
{
    FILE *r;

    freopen("rv06.err", "w", stderr);
    perror("x");
    fflush(stderr);
    r = fopen("rv06.err", "r");
    if (r) {
        if (!fgets(buf, 120, r))
            buf[0] = 0;
        fclose(r);
    } else {
        buf[0] = 0;
    }
}

static void *child(void *arg)
{
    (void)arg;
    while (!main_ack)
        ;
    (void)strtol("99999999999999999999999999", 0, 10);   /* ERANGE */
    cap(msg_child);
    return 0;
}

int main(void)
{
    pthread_t t;
    void *res = 0;

    (void)fopen("/nonexistent-rv06", "r");               /* ENOENT */
    cap(msg_main);
    if (pthread_create(&t, 0, child, 0) != 0)
        return 2;
    main_ack = 1;
    if (pthread_join(t, &res) != 0)
        return 3;
    cap(msg_main);                                       /* re-read main's errno */
    if (strcmp(msg_main, msg_child) == 0) {
        printf("main's errno was clobbered by the child: %s\n", msg_main);
        return 1;
    }
    return 0;
}
