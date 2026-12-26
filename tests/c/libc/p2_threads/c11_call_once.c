// FEATURES: libc.threads.call_once libc.threads.once_flag libc.threads.ONCE_FLAG_INIT
// call_once runs the routine exactly once under a thread race.
// ORACLE: any
// TIMEOUT: 20
#include <threads.h>
#include "aux/p2t.h"

static once_flag g_flag = ONCE_FLAG_INIT;
static int g_calls;
static p2t_gate_t g_done;

static void init(void)
{
    g_calls++;
    p2t_sleep_ms(20);
}

static int racer(void *arg)
{
    p2t_slot_t *s = arg;
    call_once(&g_flag, init);
    if (g_calls != 1) s->err = 1;
    p2t_gate_open(&g_done);
    return 0;
}

int main(void)
{
    thrd_t t[6];
    p2t_slot_t slots[6] = {0};
    if (p2t_gate_init(&g_done) != 0) return 1;
    for (int i = 0; i < 6; i++)
        if (thrd_create(&t[i], racer, &slots[i]) != thrd_success) return 2;
    for (int i = 0; i < 6; i++) {
        int res = -1;
        if (thrd_join(t[i], &res) != thrd_success) return 3;
        if (res) return 4 + res;
        if (slots[i].err) return 10 + slots[i].err;
    }
    if (g_calls != 1) return 5;
    return 0;
}
