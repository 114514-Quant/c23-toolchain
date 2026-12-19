/* sigaction.c — sigaction(). lean-c23 PH2-POSIX-PROC.
 *
 * Converts the POSIX struct sigaction (bits/posix_signal.h) to the Linux
 * kernel rt_sigaction layout: the kernel always gets SA_RESTORER plus the
 * __c23_sigrestorer trampoline, the 8-byte signal mask travels in the
 * kernel's mask slot, and the 32-bit sa_flags are zero-extended (the
 * kernel flag values, including SA_RESETHAND 0x80000000, are unsigned).
 */
#define _POSIX_C_SOURCE 200809L
#include "sigaction_impl.h"

int sigaction(int sig, const struct sigaction *restrict act,
              struct sigaction *restrict old)
{
	struct k_sigaction ka, ko;

	if (act) {
		ka.handler = (void *)act->sa_handler;
		ka.flags = (unsigned long)(unsigned int)act->sa_flags | _K_SA_RESTORER;
		ka.restorer = __c23_sigrestorer;
		ka.mask = act->sa_mask.__bits[0];
	}
	if (__syscall_ret(__c23_k_sigaction(sig, act ? &ka : 0, old ? &ko : 0)) < 0)
		return -1;
	if (old) {
		old->sa_handler = (__c23_sighandler)ko.handler;
		old->sa_flags = (int)(ko.flags & ~_K_SA_RESTORER);
		old->sa_mask.__bits[0] = ko.mask;
	}
	return 0;
}
