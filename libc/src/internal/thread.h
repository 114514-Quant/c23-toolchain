/* LOCKED (Leader-owned, phase 2 / ELEC-500): internal threads contract of the C library
 * (docs/PHASE2.md §Threads and §TLS ABI).
 *
 * TLS ABI (x86-64 "variant II", local-exec model only, static executables):
 *  - %fs base = thread pointer TP = address of the thread control block (TCB); the first word of
 *    the TCB is TP itself (so `mov %fs:0, %reg` yields TP — the compiler relies on this).
 *  - the PT_TLS image (initialised .tdata followed by zeroed .tbss, memsz bytes, alignment A) is
 *    placed immediately below TP: the block starts at TP - round_up(memsz, A); a thread-local
 *    object with offset `o` in the TLS segment lives at TP - round_up(memsz, A) + o, which is what
 *    the linker writes for R_X86_64_TPOFF32 (`sym@tpoff`).
 *  - the main thread's TLS block and TCB are set up by the startup code before main and before
 *    any constructor runs (PT_TLS is found through AT_PHDR/AT_PHNUM of the auxiliary vector);
 *    each new thread gets its own copy (pthread_create). Programs without PT_TLS still get a TCB.
 *  - `errno` becomes a thread-local object once task PH2-LIBC-REENTRANT lands.
 * Implemented by task PH2-PTHREAD-CORE (libc/src/thread/, libc/arch/x86_64/clone.s, start code);
 * futex helpers in libc/src/internal/futex.c (LOCKED).
 */
#ifndef _C23_THREAD_INTERNAL_H
#define _C23_THREAD_INTERNAL_H

#include <time.h>

/* --- futex (libc/src/internal/futex.c) --- */
/* Wait while *addr == val; `timeout` (relative, may be NULL) as for FUTEX_WAIT. Returns 0 or -errno. */
int __futex_wait(volatile int *addr, int val, const struct timespec *timeout);
/* Wait with an absolute CLOCK_REALTIME deadline (FUTEX_WAIT_BITSET|FUTEX_CLOCK_REALTIME). */
int __futex_wait_abs(volatile int *addr, int val, const struct timespec *abstime);
/* Wake up to n waiters; returns the number woken or -errno. */
int __futex_wake(volatile int *addr, int n);

/* --- thread identity (PH2-PTHREAD-CORE) --- */
/* Kernel thread id of the calling thread (cached in the TCB; the main thread's is set at startup). */
int __c23_gettid(void);
/* Number of threads ever created besides the main thread (0 = the program is still single-threaded;
 * locks may use it to skip atomic operations). */
extern volatile int __c23_threads_started;

#endif
