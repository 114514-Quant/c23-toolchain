// FEATURES: libc.setjmp_posix._setjmp libc.setjmp_posix._longjmp libc.setjmp.jmp_buf
// EXIT: 0
// ORACLE: none
// CFLAGS: -O1 -D_DEFAULT_SOURCE
// SKIP-HOST: reads a plain local modified between _setjmp and _longjmp (indeterminate in ISO C 7.13.2.1p3); pins c23cc's callsSetjmp handling, clang may keep it in a register
// _setjmp/_longjmp: same save/restore contract as setjmp/longjmp in this
// libc (no signal mask handling). _longjmp(env, 0) makes _setjmp return 1.
// `passes` is a plain local modified across the jumps: the optimiser must
// keep it in memory (C23/Opt/SSA.lean callsSetjmp recognizes "_setjmp").
#include <setjmp.h>

static jmp_buf a, b;

int main(void) {
    int passes = 0;
    int r = _setjmp(a);
    passes++;
    if (r == 0) { _longjmp(a, 0); return 1; }
    if (r != 1) return 2;           /* _longjmp(a, 0) makes _setjmp return 1 */
    if (passes != 2) return 3;      /* FAILS at -O1 if _setjmp is not returns-twice */
    r = _setjmp(b);
    passes++;
    if (r == 0) { _longjmp(b, 42); return 4; }
    if (r != 42) return 5;
    if (passes != 4) return 6;
    return 0;
}
