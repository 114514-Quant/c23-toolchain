// FEATURES: libc.setjmp.setjmp libc.setjmp.longjmp libc.setjmp.jmp_buf
// EXIT: 0
// ORACLE: any
#include <setjmp.h>

static jmp_buf env;

int main(void) {
    int r = setjmp(env);
    if (r == 0) {
        longjmp(env, 0);               /* 0 becomes 1 */
        return 1;
    }
    if (r != 1) return 2;
    return 0;
}
