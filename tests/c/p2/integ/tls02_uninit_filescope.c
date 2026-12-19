// FEATURES: lang.decl.thread-local lang.thread.tls
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls02 — integration: an uninitialised file-scope _Thread_local object is
 * zero-initialised (lands in .tbss) and is writable.
 * gcc 13 / glibc: prints 0 then 5.
 */
#include <stdio.h>

static _Thread_local int x;

int main(void)
{
    printf("%d\n", x);
    x = 5;
    printf("%d\n", x);
    return 0;
}
