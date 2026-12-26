/* sched.c - binary-heap priority scheduler and round-robin simulator. */
#include "sched.h"

#include <string.h>

/* ---- binary heap of ready tasks, keyed (prio desc, arrive asc, idx) ---- */

struct heap {
  int item[SCHED_MAX];
  int size;
};

static int before(const struct task *t, int a, int b) {
  if (t[a].prio != t[b].prio)
    return t[a].prio > t[b].prio;
  if (t[a].arrive != t[b].arrive)
    return t[a].arrive < t[b].arrive;
  return a < b;
}

static void heap_push(struct heap *h, const struct task *t, int idx) {
  int i = h->size++;
  h->item[i] = idx;
  while (i > 0) {
    int parent = (i - 1) / 2;
    if (!before(t, h->item[i], h->item[parent]))
      break;
    int tmp = h->item[i];
    h->item[i] = h->item[parent];
    h->item[parent] = tmp;
    i = parent;
  }
}

static int heap_pop(struct heap *h, const struct task *t) {
  int top = h->item[0];
  h->item[0] = h->item[--h->size];
  int i = 0;
  for (;;) {
    int l = 2 * i + 1, r = 2 * i + 2, best = i;
    if (l < h->size && before(t, h->item[l], h->item[best]))
      best = l;
    if (r < h->size && before(t, h->item[r], h->item[best]))
      best = r;
    if (best == i)
      break;
    int tmp = h->item[i];
    h->item[i] = h->item[best];
    h->item[best] = tmp;
    i = best;
  }
  return top;
}

static void result_init(struct sched_result *out, int n) {
  memset(out, 0, sizeof *out);
  for (int i = 0; i < n; i++)
    out->stat[i].first_start = (unsigned)-1;
}

static void result_add(struct sched_result *out, int task, unsigned start,
                       unsigned len) {
  if (out->nruns < SCHED_MAX_RUNS) {
    out->runs[out->nruns].task = task;
    out->runs[out->nruns].start = start;
    out->runs[out->nruns].len = len;
    out->nruns++;
  }
  if (start < out->stat[task].first_start)
    out->stat[task].first_start = start;
}

/* ---- non-preemptive priority ---- */

void sched_priority(const struct task *tasks, int n,
                    struct sched_result *out) {
  struct heap ready = {0};
  unsigned now = 0, done = 0;
  int arrived[SCHED_MAX] = {0};

  result_init(out, n);
  while (done < (unsigned)n) {
    for (int i = 0; i < n; i++)
      if (!arrived[i] && tasks[i].arrive <= now) {
        heap_push(&ready, tasks, i);
        arrived[i] = 1;
      }
    if (ready.size == 0) {
      now++;                     /* idle tick before next arrival */
      continue;
    }
    int i = heap_pop(&ready, tasks);
    result_add(out, i, now, tasks[i].burst);
    now += tasks[i].burst;
    out->stat[i].finish = now;
    out->stat[i].turnaround = now - tasks[i].arrive;
    out->stat[i].waiting = out->stat[i].turnaround - tasks[i].burst;
    done++;
  }
  out->makespan = now;
}

/* ---- round robin over a FIFO ring ---- */

void sched_rr(const struct task *tasks, int n, unsigned quantum,
              struct sched_result *out) {
  int queue[SCHED_MAX * 2];
  int qhead = 0, qtail = 0, qcount = 0;
  unsigned remain[SCHED_MAX];
  unsigned now = 0, done = 0;
  int arrived[SCHED_MAX] = {0};

  result_init(out, n);
  for (int i = 0; i < n; i++)
    remain[i] = tasks[i].burst;

  while (done < (unsigned)n) {
    for (int i = 0; i < n; i++)
      if (!arrived[i] && tasks[i].arrive <= now) {
        queue[qtail] = i;
        qtail = (qtail + 1) % (SCHED_MAX * 2);
        qcount++;
        arrived[i] = 1;
      }
    if (qcount == 0) {
      now++;
      continue;
    }
    int i = queue[qhead];
    qhead = (qhead + 1) % (SCHED_MAX * 2);
    qcount--;
    unsigned slice = remain[i] < quantum ? remain[i] : quantum;
    result_add(out, i, now, slice);
    now += slice;
    remain[i] -= slice;
    if (remain[i] == 0) {
      out->stat[i].finish = now;
      out->stat[i].turnaround = now - tasks[i].arrive;
      out->stat[i].waiting = out->stat[i].turnaround - tasks[i].burst;
      done++;
    } else {
      out->stat[i].preempted++;
      /* tasks arriving during this slice enter the queue before i */
      for (int k = 0; k < n; k++)
        if (!arrived[k] && tasks[k].arrive <= now) {
          queue[qtail] = k;
          qtail = (qtail + 1) % (SCHED_MAX * 2);
          qcount++;
          arrived[k] = 1;
        }
      queue[qtail] = i;
      qtail = (qtail + 1) % (SCHED_MAX * 2);
      qcount++;
    }
  }
  out->makespan = now;
}
