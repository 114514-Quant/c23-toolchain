// FEATURES: libc.setjmp_posix.sigjmp_buf
// MODE: compile-fail
// CFLAGS: -std=c17
// ORACLE: gcc
// Strict ISO C17 with no feature macros: bits/features.h hides the POSIX/BSD
// setjmp extensions, so sigjmp_buf/sigsetjmp/siglongjmp/_setjmp/_longjmp must
// all be undeclared here (glibc 2.39 agrees for the sig* names).
#include <setjmp.h>

int main(void) {
    sigjmp_buf env;
    (void)env;
    return 0;
}
