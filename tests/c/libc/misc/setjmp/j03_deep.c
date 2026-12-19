// FEATURES: libc.setjmp.setjmp libc.setjmp.longjmp libc.setjmp.jmp_buf
// EXIT: 0
// ORACLE: any
#include <setjmp.h>

static jmp_buf env;

static void f3(void) { longjmp(env, 7); }
static void f2(void) { f3(); }
static void f1(void) { f2(); }

int main(void) {
    int r = setjmp(env);
    if (r == 0) {
        f1();
        return 1;                      /* f1 must not return */
    }
    if (r != 7) return 2;
    return 0;
}
