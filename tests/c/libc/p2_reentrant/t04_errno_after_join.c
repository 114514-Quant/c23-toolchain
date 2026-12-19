#define _GNU_SOURCE
// FEATURES: libc.errno.errno libc.pthread.pthread_create libc.pthread.pthread_join libc.unistd.close
// After all worker threads have exited, the main thread's errno object is
// still the one it started with and still works for syscalls.
#include <errno.h>
#include <pthread.h>
#include <unistd.h>

#define N 4

static volatile int child_errno_seen;

static void *w(void *arg)
{
    (void)arg;
    errno = 4321;
    close(-1);
    if (errno == EBADF) child_errno_seen = 1;
    return 0;
}

int main(void)
{
    pthread_t t[N];
    errno = 777;
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, w, 0) != 0) return 2;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 3;
    if (!child_errno_seen) return 4;  /* children saw their own EBADF */
    if (errno != 777) return 5;       /* main's value untouched */
    close(-1);
    if (errno != EBADF) return 6;     /* main's errno still live */
    return 0;
}
