// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init
// CFLAGS: -ftls-model=local-exec
// ORACLE: gcc
/* tls08 — integration: many TLS variables of mixed types and alignments in one
 * program; every one must get its own storage with the right initial value and
 * the right tpoff (ELEC-567 defect 2: with a single small variable the block
 * rounding decides whether the initialiser is readable).
 * gcc 13 / glibc: prints 1 (all checks pass).
 */
#include <stdio.h>

static _Thread_local char  c1 = 'x';
static _Thread_local char  c2;
static _Thread_local short s1 = -300;
static _Thread_local short s2;
static _Thread_local int   i1 = 100000;
static _Thread_local int   i2;
static _Thread_local long  l1 = -5000000000L;
static _Thread_local long  l2;
static _Thread_local unsigned u1 = 4000000000u;
static _Thread_local _Alignas(16) long long a1 = 77;

int main(void)
{
    c2 = c1 + 1;                    /* 'y' */
    s2 = (short)(s1 * 2);           /* -600 */
    i2 = i1 / 4;                    /* 25000 */
    l2 = l1 * 2;                    /* -10000000000 */
    u1 -= 1;                        /* 3999999999 */
    a1 += 3;                        /* 80 */
    printf("%d\n",
           c1 == 'x' && c2 == 'y' &&
           s1 == -300 && s2 == -600 &&
           i1 == 100000 && i2 == 25000 &&
           l1 == -5000000000L && l2 == -10000000000L &&
           u1 == 3999999999u && a1 == 80);
    return 0;
}
