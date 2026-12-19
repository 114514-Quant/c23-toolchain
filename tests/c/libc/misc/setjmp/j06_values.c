// FEATURES: libc.setjmp.setjmp libc.setjmp.longjmp libc.setjmp.jmp_buf
// EXIT: 0
// ORACLE: any
#include <setjmp.h>

static jmp_buf env;

int main(void) {
    int r = setjmp(env);
    if (r == 0) {
        longjmp(env, 256);
        return 1;
    }
    if (r != 256) return 2;

    r = setjmp(env);
    if (r == 0) {
        longjmp(env, -5);
        return 3;
    }
    if (r != -5) return 4;             /* any nonzero value passes through */
    return 0;
}
