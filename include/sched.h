/* <sched.h> — POSIX scheduling subset (phase 2, ELEC-500). LOCKED specification header.
 * Implemented by task PH2-PTHREAD-CORE. */
#ifndef _C23_SCHED_H
#define _C23_SCHED_H
#ifdef __cplusplus
extern "C" {
#endif
struct sched_param { int sched_priority; };
#define SCHED_OTHER 0
#define SCHED_FIFO  1
#define SCHED_RR    2
int sched_yield(void);
#ifdef __cplusplus
}
#endif
#endif
