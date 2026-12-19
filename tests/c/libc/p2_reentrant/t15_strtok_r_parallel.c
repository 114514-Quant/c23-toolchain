#define _GNU_SOURCE
// FEATURES: libc.string_posix.strtok_r libc.pthread.pthread_create libc.pthread.pthread_join
// strtok_r() keeps its position in the caller's save pointer: threads
// tokenizing their own strings concurrently must each get their own token
// sequence, unaffected by the others.
#include <string.h>
#include <pthread.h>

#define N 4

static char bufs[N][64];
static const char *expect[N] = { "a", "bb", "ccc", "dddd" };
static volatile int fails;

static void *w(void *arg)
{
    long id = (long)arg;
    char *save = 0;
    char *tok = strtok_r(bufs[id], "-", &save);
    if (!tok || strcmp(tok, expect[id]) != 0) { fails = 1; return 0; }
    tok = strtok_r(0, "-", &save);
    if (!tok || strcmp(tok, expect[id]) != 0) { fails = 2; return 0; }
    tok = strtok_r(0, "-", &save);
    if (tok != 0) { fails = 3; return 0; }
    return 0;
}

int main(void)
{
    pthread_t t[N];
    for (int i = 0; i < N; i++) {
        memset(bufs[i], 0, sizeof bufs[i]);
        strcat(bufs[i], expect[i]);
        strcat(bufs[i], "-");
        strcat(bufs[i], expect[i]);
    }
    for (int i = 0; i < N; i++)
        if (pthread_create(&t[i], 0, w, (void *)(long)i) != 0) return 2;
    for (int i = 0; i < N; i++)
        if (pthread_join(t[i], 0) != 0) return 3;
    return fails;
}
