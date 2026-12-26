// FEATURES: libc.setjmp.setjmp libc.setjmp.longjmp libc.setjmp.jmp_buf
// EXIT: 0
// ORACLE: any
#include <setjmp.h>

static jmp_buf env;

int main(void) {
    volatile int count = 0;
    int r = setjmp(env);
    count++;
    if (r < 3)
        longjmp(env, r + 1);
    if (r != 3) return 1;
    if (count != 4) return 2;          /* setjmp returned 4 times: 0, 1, 2, 3 */
    return 0;
}
