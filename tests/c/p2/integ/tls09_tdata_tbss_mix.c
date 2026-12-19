// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls09 — integration: .tdata and .tbss mixed in one object.  The initialised
 * part must keep its values, the zero-sized-in-file part must read as zero,
 * and the two variables must not overlap.
 * gcc accepts `__thread` as a GNU extension spelled the same as _Thread_local;
 * both spellings share the TLS machinery.
 */
#include <stdio.h>

static __thread int inited = 5;      /* .tdata */
static __thread int zeroed;          /* .tbss  */

int main(void)
{
    if (inited != 5 || zeroed != 0)
        return 1;
    if (&inited == &zeroed)
        return 2;
    zeroed = inited * 10;            /* 50 */
    inited = 0;
    printf("%d %d\n", inited, zeroed);
    return 0;
}
