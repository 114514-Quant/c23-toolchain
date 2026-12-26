// FEATURES: libc.setjmp.setjmp libc.setjmp.longjmp libc.setjmp_posix.sigsetjmp libc.setjmp_posix.siglongjmp
// CFLAGS: -std=c17 -D_XOPEN_SOURCE=600
// EXIT: 0
// ORACLE: any
// Lua-style LUAI_TRY/LUAI_THROW error handling in a strict dialect: the POSIX
// names must be visible with _XOPEN_SOURCE=600 even under -std=c17, and the
// volatile flag must survive the jump.
#include <setjmp.h>

static sigjmp_buf try_env;
static volatile int thrown = 0;

static void luai_throw(int code) { thrown = code; siglongjmp(try_env, code); }

int main(void) {
    int code = sigsetjmp(try_env, 1);
    if (code == 0) {
        luai_throw(42);
        return 1;                    /* luai_throw must not return */
    }
    if (thrown != 42) return 2;
    if (code != 42) return 3;
    return 0;
}
