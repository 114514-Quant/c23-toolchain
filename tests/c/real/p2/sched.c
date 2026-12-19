/* sched.c - driver: compare priority and round-robin over one task set.
 *
 * Runs both policies over a fixed arrival/burst/priority table, prints
 * the timeline of contiguous runs and per-task turnaround/waiting
 * statistics, then checks the heap ordering with a few probes.
 */
#include <stdio.h>
#include <string.h>

#include "aux/sched.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.data-structures lang.prog.sort lang.std.c11-mode lang.decl.struct lang.decl.array-declarator lang.expr.pointer-arith lang.stmt.while lang.func.recursion
// FEATURES-END

// CFLAGS: -std=c11
// FILES: aux/sched.c

static const struct task kTasks[] = {
    {"web", 0, 5, 2},
    {"disk", 1, 4, 4},
    {"net", 2, 3, 3},
    {"gc", 6, 2, 5},
    {"log", 7, 4, 1},
};

#define NT ((int)(sizeof kTasks / sizeof kTasks[0]))

static void print_result(const char *policy, const struct sched_result *r) {
  printf("== %s (makespan=%u)\n", policy, r->makespan);
  for (int i = 0; i < r->nruns; i++)
    printf("  %2u..%-2u %s\n", r->runs[i].start,
           r->runs[i].start + r->runs[i].len, kTasks[r->runs[i].task].name);
  for (int i = 0; i < NT; i++)
    printf("  %-4s start=%-2u finish=%-2u turn=%-2u wait=%-2u pre=%u\n",
           kTasks[i].name, r->stat[i].first_start, r->stat[i].finish,
           r->stat[i].turnaround, r->stat[i].waiting, r->stat[i].preempted);
}

/* Independent check: sum of bursts equals makespan (no idle in this set). */
static int check_makespan(const struct sched_result *r) {
  unsigned total = 0;
  for (int i = 0; i < NT; i++)
    total += kTasks[i].burst;
  return r->makespan == total;
}

int main(void) {
  struct sched_result prio, rr;

  sched_priority(kTasks, NT, &prio);
  print_result("priority", &prio);
  printf("makespan check: %s\n", check_makespan(&prio) ? "ok" : "FAIL");

  sched_rr(kTasks, NT, 2, &rr);
  print_result("rr q=2", &rr);
  printf("makespan check: %s\n", check_makespan(&rr) ? "ok" : "FAIL");



  /* Priority order sanity: web (only task at t=0) first, then disk
   * (prio 4) before net (prio 3), and gc (prio 5) before net. */
  {
    int first[NT];
    for (int i = 0; i < NT; i++)
      first[i] = -1;
    for (int i = 0; i < prio.nruns; i++)
      if (first[prio.runs[i].task] < 0)
        first[prio.runs[i].task] = i;
    printf("order: %s\n",
           first[0] < first[1] && first[1] < first[2] && first[3] < first[2]
               ? "ok"
               : "FAIL");
  }

  /* RR fairness: every task gets at least one slice of quantum length. */
  {
    int all_sliced = 1;
    for (int i = 0; i < NT; i++) {
      unsigned sliced = 0;
      for (int k = 0; k < rr.nruns; k++)
        if (rr.runs[k].task == i)
          sliced += rr.runs[k].len;
      if (sliced != kTasks[i].burst)
        all_sliced = 0;
    }
    printf("rr slices: %s\n", all_sliced ? "ok" : "FAIL");
  }

  /* Idle-gap scenario: the CPU is idle until the lone task arrives. */
  {
    static const struct task late[] = {
        {"boot", 0, 2, 1},
        {"probe", 9, 3, 1},
    };
    struct sched_result r;
    sched_priority(late, 2, &r);
    printf("== idle gap (makespan=%u)\n", r.makespan);
    for (int i = 0; i < r.nruns; i++)
      printf("  %2u..%-2u %s\n", r.runs[i].start,
             r.runs[i].start + r.runs[i].len, late[r.runs[i].task].name);
    printf("idle gap: %s\n",
           r.runs[1].start == 9 && r.makespan == 12 ? "ok" : "FAIL");
  }
  return 0;
}
