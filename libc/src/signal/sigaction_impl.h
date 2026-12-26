/* sigaction_impl.h — kernel rt_sigaction ABI shared by the signal modules.
 * lean-c23 PH2-POSIX-PROC.
 *
 * The kernel struct for x86-64 (sigsetsize = 8) is
 *   { void *handler; unsigned long flags; void *restorer; unsigned long mask; }
 * and the kernel requires SA_RESTORER with a valid trampoline
 * (libc/arch/x86_64/sigrestorer.s). The POSIX struct sigaction exposed by
 * <bits/posix_signal.h> is converted in libc/src/signal/sigaction.c.
 */
#ifndef _C23_SIGACTION_IMPL_H
#define _C23_SIGACTION_IMPL_H

#include <signal.h>
#include "../internal/syscall.h"

struct k_sigaction {
	void *handler;
	unsigned long flags;
	void *restorer;
	unsigned long mask;
};

#define _K_SA_RESTORER 0x04000000UL

extern void __c23_sigrestorer(void);

/* Raw kernel call: act/old may be NULL. Returns 0 or -errno. */
static inline long __c23_k_sigaction(int sig, const struct k_sigaction *act,
                                     struct k_sigaction *old)
{
	return __syscall4(SYS_rt_sigaction, sig, (long)act, (long)old, 8);
}

#endif /* !_C23_SIGACTION_IMPL_H */
