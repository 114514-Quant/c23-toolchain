// FEATURES: libc.setjmp.setjmp libc.setjmp.longjmp libc.setjmp.jmp_buf
// EXIT: 0
// ORACLE: any
#include <setjmp.h>

static jmp_buf env;

int main(void) {
    int r = setjmp(env);
    if (r == 0) {
        longjmp(env, 42);
        return 1;                      /* longjmp must not return here */
    }
    if (r != 42) return 2;
    return 0;
}
