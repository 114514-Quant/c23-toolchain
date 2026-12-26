/* <bits/posix_setjmp.h> — POSIX/GNU extensions of <setjmp.h>. lean-c23 FIX-783-SETJMP .
 *
 * Included from <setjmp.h>; never include it directly.  Adds the BSD _setjmp/_longjmp
 * aliases and — when __C23_POSIX_VISIBLE (bits/features.h) — the POSIX sigsetjmp/siglongjmp pair
 * with sigjmp_buf, on top of the LOCKED jmp_buf layout (include/setjmp.h).
 *
 * sigjmp_buf layout (x86-64, 80 bytes, 8-byte aligned; matched by libc/arch/x86_64/setjmp.s):
 *   [0..7]  the eight jmp_buf slots (LOCKED contract, identical to jmp_buf)
 *   [8]     __mask_was_saved: 1 = __saved_mask holds the mask captured by
 *           sigsetjmp(env, 1); siglongjmp restores it with rt_sigprocmask(SIG_SETMASK)
 *   [9]     __saved_mask:    the kernel sigset (8 bytes on x86-64, same width as sigset_t)
 */
#ifndef _C23_BITS_POSIX_SETJMP_H
#define _C23_BITS_POSIX_SETJMP_H

#include <setjmp.h> /* jmp_buf, __c23_jmp_slot, bits/features.h (also lets the header stand alone) */

/* BSD alias.  glibc declares _setjmp unconditionally; like this libc's setjmp it
 * never saves or restores a signal mask. */
int _setjmp(jmp_buf env);

#if __C23_POSIX_VISIBLE

typedef struct __c23_sigjmp_buf {
	__c23_jmp_slot __jb[8];          /* slots 0-7: identical to jmp_buf (LOCKED) */
	__c23_jmp_slot __mask_was_saved; /* 0 = siglongjmp must not touch the mask */
	__c23_jmp_slot __saved_mask;     /* kernel sigset, 8 bytes on x86-64 */
} sigjmp_buf[1];                     /* array of 1: decays to a pointer when passed,
                                        exactly like jmp_buf (LOCKED contract) */

/* sigsetjmp must be a macro (POSIX); it expands to __sigsetjmp, which the optimiser
 * treats like setjmp (C23/Opt/SSA.lean callsSetjmp) so locals live across it stay in
 * memory.  Saves the signal mask with rt_sigprocmask(SIG_BLOCK, NULL, ...) iff
 * savemask is nonzero.  Returns 0 directly, val (min 1) after siglongjmp. */
int __sigsetjmp(sigjmp_buf env, int savemask);
#define sigsetjmp(env, savemask) __sigsetjmp(env, savemask)

_Noreturn void siglongjmp(sigjmp_buf env, int val);

/* BSD alias, gated like the sig* pair: glibc wants __USE_MISC||__USE_XOPEN, the
 * closest gate this libc has is __C23_POSIX_VISIBLE (divergence documented in ELEC-785 visibility analysis). */
_Noreturn void _longjmp(jmp_buf env, int val);

#endif /* __C23_POSIX_VISIBLE */

#endif /* !_C23_BITS_POSIX_SETJMP_H */
