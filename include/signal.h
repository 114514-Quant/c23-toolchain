/* signal.h — C23 (ISO/IEC 9899:2024) §7.14. lean-c23 Wave-1 specification.
 *
 * Signal numbers follow the Linux x86-64 kernel ABI so that the libc can
 * forward them to SYS_rt_sigaction / SYS_kill unchanged.
 */
#ifndef _C23_SIGNAL_H
#define _C23_SIGNAL_H

#ifdef __cplusplus
extern "C" {
#endif

/* C23 §7.14.1.1p3: sig_atomic_t is the (possibly volatile-qualified) integer
 * type of the object that can be accessed as an atomic entity. */
typedef int sig_atomic_t;

/* Signal numbers (Linux x86-64). */
#define SIGHUP     1
#define SIGINT     2
#define SIGQUIT    3
#define SIGILL     4
#define SIGTRAP    5
#define SIGABRT    6
#define SIGIOT     SIGABRT
#define SIGBUS     7
#define SIGFPE     8
#define SIGKILL    9
#define SIGUSR1   10
#define SIGSEGV   11
#define SIGUSR2   12
#define SIGPIPE   13
#define SIGALRM   14
#define SIGTERM   15
#define SIGCHLD   17
#define SIGCONT   18
#define SIGSTOP   19
#define SIGTSTP   20
#define SIGTTIN   21
#define SIGTTOU   22
#define SIGURG    23
#define SIGXCPU   24
#define SIGXFSZ   25
#define SIGVTALRM 26
#define SIGPROF   27
#define SIGWINCH  28
#define SIGIO     29
#define SIGPOLL   SIGIO
#define SIGSYS    31

typedef void (*__c23_sighandler)(int);

#define SIG_DFL ((__c23_sighandler) 0)      /* default handling            */
#define SIG_IGN ((__c23_sighandler) 1)      /* ignore signal               */
#define SIG_ERR ((__c23_sighandler) -1)     /* error return of signal()    */

/* Installs handler as the disposition of sig; returns the previous
 * disposition, or SIG_ERR on failure. */
void (*signal(int sig, void (*handler)(int)))(int);

/* Sends the signal sig to the running program. Returns 0 on success. */
int raise(int sig);

#ifdef __cplusplus
}
#endif

/* Phase 2 (ELEC-500): POSIX/GNU extensions, hidden in strict ISO modes (docs/PHASE2.md). */
#include <bits/features.h>
#if __C23_POSIX_VISIBLE
#include <bits/posix_signal.h>
#endif

#endif /* !_C23_SIGNAL_H */
