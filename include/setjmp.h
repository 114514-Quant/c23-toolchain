/* setjmp.h — C23 (ISO/IEC 9899:2024) §7.13. lean-c23 Wave-1 specification.
 *
 * jmp_buf layout contract (x86-64 System V, matched by libc/arch/x86_64/setjmp.s):
 *   [0] rbx   [1] rsp (post-call stack pointer)   [2] rbp
 *   [3] r12   [4] r13                             [5] r14
 *   [6] r15   [7] rip (return address of the setjmp call)
 * 8 slots of 8 bytes = 64 bytes total.
 */
#ifndef _C23_SETJMP_H
#define _C23_SETJMP_H

#ifdef __cplusplus
extern "C" {
#endif

typedef long long __c23_jmp_slot;
typedef __c23_jmp_slot jmp_buf[8];

/* Returns 0 when called directly, or the value passed to longjmp (at least 1). */
int setjmp(jmp_buf env);
#define setjmp(env) setjmp(env)

/* Restores the environment saved by the most recent setjmp(env) that has not
 * returned in the meantime. A val of 0 makes setjmp return 1. Never returns. */
_Noreturn void longjmp(jmp_buf env, int val);


/* POSIX/GNU extensions: _setjmp/_longjmp always; sigsetjmp/siglongjmp/sigjmp_buf
 * when the visibility gate in bits/features.h is on. ELEC-783 MAN122. */
#include <bits/features.h>
#include <bits/posix_setjmp.h>

#ifdef __cplusplus
}
#endif

#endif /* !_C23_SETJMP_H */
