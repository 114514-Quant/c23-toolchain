// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls06 — integration: TLS object with alignment 16 (_Alignas(16)).
 * The value must be readable and the address 16-byte aligned.
 * gcc 13 / glibc: prints 99, 1.
 */
#include <stdio.h>

static _Thread_local _Alignas(16) long long v = 99;

int main(void)
{
    printf("%lld\n", v);
    v += 1;
    printf("%d\n", v == 100 && ((unsigned long)&v % 16) == 0);
    return 0;
}
