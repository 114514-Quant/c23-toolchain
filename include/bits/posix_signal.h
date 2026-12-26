/* posix_signal.h — POSIX signal extensions for <signal.h>. lean-c23 PH2-POSIX-PROC.
 *
 * Included from <signal.h> only when __C23_POSIX_VISIBLE (bits/features.h).
 * This is the POSIX.1 subset named by the phase-2 contract (docs/PHASE2.md):
 * sigset_t sized to the Linux x86-64 kernel signal mask (8 bytes = signals
 * 1..64, the sigsetsize every rt_* signal syscall below passes), struct
 * sigaction with the POSIX field set (the implementation converts to the
 * kernel's rt_sigaction layout and installs the SA_RESTORER trampoline
 * libc/arch/x86_64/sigrestorer.s itself), the sigset manipulation functions,
 * and sigaction/sigprocmask/sigpending/sigsuspend/kill.
 */
#ifndef __C23_BITS_POSIX_SIGNAL_H
#define __C23_BITS_POSIX_SIGNAL_H

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __C23_PID_T_DEFINED
#define __C23_PID_T_DEFINED
typedef int pid_t;
#endif

/* The kernel signal mask for x86-64 is 8 bytes (signals 1..64); 8 is the
 * sigsetsize every rt_* signal syscall below passes. */
typedef struct {
	unsigned long __bits[1];
} sigset_t;

/* Linux signal numbers <signal.h> does not name (16 SIGSTKFLT, 30 SIGPWR,
 * the BSD aliases and the realtime range). Guarded so a later definition
 * in <signal.h> wins without a redefinition warning. */
#ifndef SIGSTKFLT
#define SIGSTKFLT 16
#endif
#ifndef SIGPWR
#define SIGPWR    30
#endif
#ifndef SIGCLD
#define SIGCLD    SIGCHLD
#endif
#ifndef SIGRTMIN
#define SIGRTMIN  34
#endif
#ifndef SIGRTMAX
#define SIGRTMAX  64
#endif

/* How sigprocmask() combines the new mask with the old one. */
#define SIG_BLOCK   0  /* set = old | set            */
#define SIG_UNBLOCK 1  /* set = old & ~set           */
#define SIG_SETMASK 2  /* set = set                  */

/* struct sigaction flags (Linux kernel values; SA_RESTORER 0x04000000 is
 * private to the implementation and never exposed here). */
#define SA_NOCLDSTOP 0x00000001  /* no SIGCHLD when a child stops          */
#define SA_NOCLDWAIT 0x00000002  /* children are not turned into zombies   */
#define SA_SIGINFO   0x00000004  /* (reserved; handler form not supported) */
#define SA_ONSTACK   0x08000000  /* (accepted, no alternate stack support) */
#define SA_RESTART   0x10000000  /* restart interrupted syscalls           */
#define SA_NODEFER   0x40000000  /* do not block the signal in its handler */
#define SA_RESETHAND 0x80000000  /* reset to SIG_DFL on handler entry      */

/* POSIX struct sigaction. sa_handler may be SIG_DFL, SIG_IGN or a function;
 * the kernel-level extra fields (flags width, restorer, mask order) are the
 * implementation's business (libc/src/signal/sigaction.c). */
struct sigaction {
	void (*sa_handler)(int);
	sigset_t sa_mask;
	int sa_flags;
};

/* Examine and change the disposition of sig. Returns 0 on success, -1 on
 * failure (invalid sig). */
int sigaction(int sig, const struct sigaction *restrict act,
              struct sigaction *restrict old);

/* Examine and change the set of blocked signals of the calling thread.
 * Returns 0 on success, -1 on failure. */
int sigprocmask(int how, const sigset_t *restrict set,
                sigset_t *restrict old);

/* Stores the set of pending (raised but blocked) signals. */
int sigpending(sigset_t *set);

/* Replaces the signal mask with *mask and waits until a signal is delivered;
 * always returns -1 (the call is interrupted by design). */
int sigsuspend(const sigset_t *mask);

/* Sends the signal sig to process or process group pid. */
int kill(pid_t pid, int sig);

/* sigset_t operations. Valid signal numbers are 1..64; anything else is
 * rejected with -1 (POSIX EINVAL). */
#define _C23_NSIG 64

static inline int sigemptyset(sigset_t *s)
{
	s->__bits[0] = 0UL;
	return 0;
}

static inline int sigfillset(sigset_t *s)
{
	s->__bits[0] = ~0UL;
	return 0;
}

static inline int sigaddset(sigset_t *s, int sig)
{
	if (sig <= 0 || sig > _C23_NSIG)
		return -1;
	s->__bits[0] |= 1UL << (sig - 1);
	return 0;
}

static inline int sigdelset(sigset_t *s, int sig)
{
	if (sig <= 0 || sig > _C23_NSIG)
		return -1;
	s->__bits[0] &= ~(1UL << (sig - 1));
	return 0;
}

static inline int sigismember(const sigset_t *s, int sig)
{
	if (sig <= 0 || sig > _C23_NSIG)
		return -1;
	return (int)((s->__bits[0] >> (sig - 1)) & 1UL);
}

#ifdef __cplusplus
}
#endif

#endif /* !__C23_BITS_POSIX_SIGNAL_H */
