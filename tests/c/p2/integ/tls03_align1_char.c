// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls03 — integration: TLS objects with alignment 1 (plain char).  The TLS
 * block size and the tpoff of every variable must use the same rounding on the
 * linker and the runtime side, or the initialiser of a later variable is
 * unreadable (ELEC-567 defect 2).
 * gcc 13 / glibc: prints 65, 0, 66, 1.
 */
#include <stdio.h>

static _Thread_local char c = 'A';      /* .tdata, align 1 */
static _Thread_local char u;            /* .tbss,  align 1 */

int main(void)
{
    printf("%d\n", (int)c);
    printf("%d\n", (int)u);
    c++;
    u = 'z';
    printf("%d\n", (int)c);
    printf("%d\n", u == 'z');
    return 0;
}
