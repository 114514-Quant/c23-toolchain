// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls05 — integration: TLS objects with alignment 8 (long / pointer).
 * gcc 13 / glibc: prints 1234567890123, 0, 1.
 */
#include <stdio.h>

static _Thread_local long l = 1234567890123L;
static _Thread_local long u;
static _Thread_local long *p;

int main(void)
{
    printf("%ld\n", l);
    printf("%ld\n", u);
    u = l / 1000;
    p = &l;
    printf("%d\n", *p == 1234567890123L && u == 1234567890L);
    return 0;
}
