/* sched.h - deterministic scheduler simulator.
 *
 * Two policies over the same task set:
 *   sched_priority - non-preemptive priority, FCFS tie-break, backed by
 *                    a binary heap of ready tasks.
 *   sched_rr       - round robin with a fixed quantum over a FIFO ring.
 * Results are contiguous runs (timeline) plus per-task statistics.
 */
#ifndef SCHED_H
#define SCHED_H

#define SCHED_MAX 8
#define SCHED_MAX_RUNS 32

struct task {
  const char *name;
  unsigned arrive;
  unsigned burst;
  int prio;                    /* higher value = more urgent */
};

struct run {
  int task;                    /* index into the task table */
  unsigned start;
  unsigned len;
};

struct sched_result {
  struct run runs[SCHED_MAX_RUNS];
  int nruns;
  struct {
    unsigned first_start;
    unsigned finish;
    unsigned turnaround;       /* finish - arrive */
    unsigned waiting;          /* turnaround - burst */
    unsigned preempted;        /* times the task was paused (RR) */
  } stat[SCHED_MAX];
  unsigned makespan;
};

/* Both functions require: n <= SCHED_MAX, burst > 0 for every task. */
void sched_priority(const struct task *tasks, int n,
                    struct sched_result *out);
void sched_rr(const struct task *tasks, int n, unsigned quantum,
              struct sched_result *out);

#endif
