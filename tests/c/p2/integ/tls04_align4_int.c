// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls04 — integration: TLS objects with the natural int alignment (4).
 * gcc 13 / glibc: prints 7, 0, 12.
 */
#include <stdio.h>

static _Thread_local int i = 7;
static _Thread_local int j;

int main(void)
{
    printf("%d\n", i);
    printf("%d\n", j);
    i += j + 5;
    printf("%d\n", i);
    return 0;
}
