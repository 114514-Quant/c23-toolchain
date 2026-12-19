// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls07 — integration: TLS object with alignment 64 (_Alignas(64)).
 * The value must be readable and the address 64-byte aligned.
 * gcc 13 / glibc: prints abc, 1.
 */
#include <stdio.h>

static _Thread_local _Alignas(64) char buf[8] = "abc";

int main(void)
{
    printf("%s\n", buf);
    buf[0] = 'd';
    printf("%d\n", buf[0] == 'd' && ((unsigned long)buf % 64) == 0);
    return 0;
}
