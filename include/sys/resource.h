/* sys/resource.h — POSIX resource limits and usage (getrlimit/setrlimit/getrusage).
 * lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * The structures follow the Linux x86-64 kernel ABI byte for byte:
 *  - getrlimit(2) (SYS_getrlimit 97) / setrlimit(2) (SYS_setrlimit 160) take
 *    struct rlimit { unsigned long rlim_cur; unsigned long rlim_max; }.
 *  - getrusage(2) (SYS_getrusage 98) fills struct rusage: two struct timeval
 *    members followed by fourteen long counters (include/uapi/linux/resource.h).
 * RLIMIT_* indices and RUSAGE_* who values are the kernel numbers.
 */
#ifndef _C23_SYS_RESOURCE_H
#define _C23_SYS_RESOURCE_H

#ifdef __cplusplus
extern "C" {
#endif

/* size_t and NULL, defined here so the header is self-contained
 * (-nostdinc). Duplicate identical typedefs/macro definitions across
 * headers are valid C. */
#ifndef _C23_SIZE_T_DEFINED
#define _C23_SIZE_T_DEFINED
typedef unsigned long size_t;
#endif
#ifndef _C23_NULL_DEFINED
#define _C23_NULL_DEFINED
#define NULL ((void *)0)
#endif

/* Resource limit type: kernel unsigned long, so RLIM_INFINITY is all ones. */
typedef unsigned long rlim_t;

#define RLIM_INFINITY   ((rlim_t)-1)
#define RLIM_SAVED_MAX  RLIM_INFINITY
#define RLIM_SAVED_CUR  RLIM_INFINITY

struct rlimit {
	rlim_t rlim_cur;   /* soft limit */
	rlim_t rlim_max;   /* hard limit (ceiling for the soft limit) */
};

/* struct timeval: kernel ABI { long tv_sec; long tv_usec; } (x86-64).
 * Defined here guarded because <sys/time.h> may also define it; identical
 * struct definitions in one translation unit are not possible in C, so the
 * guard keeps both headers includable together. */
#ifndef _C23_TIMEVAL_DEFINED
#define _C23_TIMEVAL_DEFINED
struct timeval {
	long tv_sec;   /* seconds */
	long tv_usec;  /* microseconds */
};
#endif

struct rusage {
	struct timeval ru_utime;   /* user CPU time used */
	struct timeval ru_stime;   /* system CPU time used */
	long ru_maxrss;    /* maximum resident set size (kilobytes) */
	long ru_ixrss;     /* integral shared memory size (unused on Linux) */
	long ru_idrss;     /* integral unshared data size (unused on Linux) */
	long ru_isrss;     /* integral stack size (unused on Linux) */
	long ru_minflt;    /* soft page faults */
	long ru_majflt;    /* hard page faults */
	long ru_nswap;     /* swaps (unused on Linux) */
	long ru_inblock;   /* block input operations */
	long ru_oublock;   /* block output operations */
	long ru_msgsnd;    /* IPC messages sent (unused on Linux) */
	long ru_msgrcv;    /* IPC messages received (unused on Linux) */
	long ru_nsignals;  /* signals received */
	long ru_nvcsw;     /* voluntary context switches */
	long ru_nivcsw;    /* involuntary context switches */
};

/* Resource indices (Linux x86-64, RLIM_NLIMITS = 16). */
#define RLIMIT_CPU        0
#define RLIMIT_FSIZE      1
#define RLIMIT_DATA       2
#define RLIMIT_STACK      3
#define RLIMIT_CORE       4
#define RLIMIT_RSS        5
#define RLIMIT_NPROC      6
#define RLIMIT_NOFILE     7
#define RLIMIT_MEMLOCK    8
#define RLIMIT_AS         9
#define RLIMIT_LOCKS      10
#define RLIMIT_SIGPENDING 11
#define RLIMIT_MSGQUEUE   12
#define RLIMIT_NICE       13
#define RLIMIT_RTPRIO     14
#define RLIMIT_RTTIME     15

/* who argument of getrusage(). */
#define RUSAGE_SELF     0
#define RUSAGE_CHILDREN (-1)
#define RUSAGE_THREAD   1

int getrusage(int who, struct rusage *r_usage);
int getrlimit(int resource, struct rlimit *rlp);
int setrlimit(int resource, const struct rlimit *rlp);

#ifdef __cplusplus
}
#endif

#endif /* !_C23_SYS_RESOURCE_H */
