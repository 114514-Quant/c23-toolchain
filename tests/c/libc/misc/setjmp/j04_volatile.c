// FEATURES: libc.setjmp.setjmp libc.setjmp.longjmp libc.setjmp.jmp_buf
// EXIT: 0
// ORACLE: any
#include <setjmp.h>

static jmp_buf env;

int main(void) {
    volatile int v = 5;
    volatile int w = 0;
    int r = setjmp(env);
    if (r == 0) {
        v = 6;
        w = 1;
        longjmp(env, 3);
        return 1;
    }
    if (r != 3) return 2;
    if (v != 6) return 3;              /* volatile locals keep their value */
    if (w != 1) return 4;
    return 0;
}
