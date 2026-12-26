// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls01 — integration: an initialised file-scope _Thread_local object has one
 * instance per thread with the right initial value (local-exec model).
 * gcc 13 / glibc: prints 42 then 7.
 */
#include <stdio.h>

static _Thread_local int x = 42;

int main(void)
{
    printf("%d\n", x);
    x = 7;
    printf("%d\n", x);
    return 0;
}
