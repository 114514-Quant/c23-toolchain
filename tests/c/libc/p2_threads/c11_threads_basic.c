// FEATURES: libc.threads.thrd_create libc.threads.thrd_join libc.threads.thrd_exit libc.threads.thrd_current libc.threads.thrd_equal libc.threads.thrd_yield libc.threads.thrd_sleep
// C11 <threads.h>: thrd_create/join with thrd_exit values, thrd_current and
// thrd_equal, thrd_yield and thrd_sleep.
// ORACLE: any
// TIMEOUT: 20
#include <stdint.h>
#include <threads.h>
#include <time.h>

static thrd_t g_main;
static int g_err[3];

static int worker(void *arg)
{
    int me = (int)(intptr_t)arg;
    if (!thrd_equal(thrd_current(), thrd_current())) g_err[me] = 1;
    if (thrd_equal(thrd_current(), g_main)) g_err[me] = 2;
    thrd_yield();
    struct timespec d = { 0, 1000 };   /* 1 microsecond */
    if (thrd_sleep(&d, 0) < 0) g_err[me] = 3;
    thrd_exit(77);                     /* same as returning 77 */
}

int main(void)
{
    g_main = thrd_current();
    if (thrd_equal(g_main, g_main) == 0) return 1;
    if (thrd_equal(g_main, thrd_current()) == 0) return 2;

    thrd_t t[3];
    for (int i = 0; i < 3; i++)
        if (thrd_create(&t[i], worker, (void *)(intptr_t)i) != thrd_success)
            return 3;
    for (int i = 0; i < 3; i++) {
        int res = -1;
        if (thrd_join(t[i], &res) != thrd_success) return 4;
        if (res != 77) return 5;
        if (g_err[i]) return 6 + g_err[i];
    }
    return 0;
}
