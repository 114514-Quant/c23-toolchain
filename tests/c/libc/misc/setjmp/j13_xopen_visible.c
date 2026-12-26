// FEATURES: libc.setjmp_posix.sigsetjmp libc.setjmp_posix.siglongjmp libc.setjmp_posix._setjmp libc.setjmp_posix._longjmp
// EXIT: 0
// ORACLE: any
// CFLAGS: -std=c17 -D_XOPEN_SOURCE=600
// _XOPEN_SOURCE=600 turns POSIX visibility on even in strict -std=c17 mode:
// all five extension names must compile and link in this dialect.
#include <setjmp.h>

static sigjmp_buf sjb;
static jmp_buf jb;

int main(void) {
    if (sigsetjmp(sjb, 1) == 0)
        return 0;
    if (_setjmp(jb) == 0)
        _longjmp(jb, 1);
    siglongjmp(sjb, 1);
    return 0;
}
