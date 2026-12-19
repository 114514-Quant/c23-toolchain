// FEATURES: lang.decl.struct lang.decl.union lang.decl.enum lang.decl.func-ptr
// FEATURES: lang.func.func-pointer-call lang.init.designated lang.expr.member
// FEATURES: lang.stmt.while lang.stmt.if lang.expr.arith
// MODE: run
// EXIT: 0
// ORACLE: any
/* An event-driven simulation core: a binary-heap priority queue holds
 * events whose payloads are a tagged union; each event kind has a callback
 * in a function-pointer table that mutates a shared simulation state struct
 * and may schedule follow-up events. A fixed seed schedule drives it. */
#include <stdio.h>
#include <string.h>

typedef enum { EV_TICK, EV_SIGNAL, EV_JOB, EV_COUNT } EvKind;

typedef struct {
  EvKind kind;
  int target;                 /* slot or worker id */
  union {
    struct { int ticks; } tick;
    struct { int signum; } sig;
    struct { int prio; long work; } job;
  } u;
} Event;

typedef struct { long time; int seq; Event ev; } Item;

/* --- min-heap ordered by (time, seq) ------------------------------------- */

typedef struct { Item heap[32]; int n; } PQueue;

static void swap(Item *a, Item *b) { Item t = *a; *a = *b; *b = t; }

static void heap_push(Item *h, int *n, Item it) {
  int i = (*n)++;
  h[i] = it;
  while (i > 0) {
    int p = (i - 1) / 2;
    if (h[p].time < h[i].time || (h[p].time == h[i].time && h[p].seq < h[i].seq))
      break;
    swap(&h[p], &h[i]);
    i = p;
  }
}

static Item heap_pop(Item *h, int *n) {
  Item top = h[0];
  h[0] = h[--(*n)];
  int i = 0;
  for (;;) {
    int l = 2 * i + 1, r = l + 1, m = i;
    if (l < *n && (h[l].time < h[m].time || (h[l].time == h[m].time && h[l].seq < h[m].seq)))
      m = l;
    if (r < *n && (h[r].time < h[m].time || (h[r].time == h[m].time && h[r].seq < h[m].seq)))
      m = r;
    if (m == i) break;
    swap(&h[i], &h[m]);
    i = m;
  }
  return top;
}

/* --- simulation state ----------------------------------------------------- */

typedef struct {
  long now;
  int seq;
  long counters[3];
  long work_done;
  int signals_seen;
  int jobs_run;
} Sim;

typedef struct { Sim *sim; PQueue *q; } Ctx;

typedef void (*Callback)(Ctx *, const Event *);

static void schedule(Ctx *c, long at, Event ev) {
  Item it = { .time = at, .seq = c->sim->seq++, .ev = ev };
  heap_push(c->q->heap, &c->q->n, it);
}

static void cb_tick(Ctx *c, const Event *e) {
  Sim *s = c->sim;
  s->counters[0] += e->u.tick.ticks;
  printf("t=%ld tick +%d -> counter0=%ld\n", s->now, e->u.tick.ticks, s->counters[0]);
  if (e->u.tick.ticks > 1) {
    Event next = { .kind = EV_TICK, .target = e->target };
    next.u.tick.ticks = e->u.tick.ticks / 2;
    schedule(c, s->now + 3, next);
  }
}

static void cb_signal(Ctx *c, const Event *e) {
  Sim *s = c->sim;
  s->signals_seen++;
  s->counters[1] += e->u.sig.signum;
  printf("t=%ld signal %d on slot %d (seen %d)\n",
         s->now, e->u.sig.signum, e->target, s->signals_seen);
}

static void cb_job(Ctx *c, const Event *e) {
  Sim *s = c->sim;
  s->jobs_run++;
  s->work_done += e->u.job.work;
  s->counters[2] += e->u.job.prio;
  printf("t=%ld job slot=%d prio=%d work=%ld (total %ld)\n",
         s->now, e->target, e->u.job.prio, e->u.job.work, s->work_done);
  if (e->u.job.prio > 1) {
    Event follow = { .kind = EV_JOB, .target = e->target };
    follow.u.job.prio = e->u.job.prio - 1;
    follow.u.job.work = e->u.job.work / 2;
    schedule(c, s->now + 2, follow);
  }
}

static const Callback CALLBACKS[EV_COUNT] = {
    [EV_TICK] = cb_tick, [EV_SIGNAL] = cb_signal, [EV_JOB] = cb_job,
};

static const char *KIND_NAMES[EV_COUNT] = { "tick", "signal", "job" };

int main(void) {
  Sim sim = { .now = 0, .seq = 0, .counters = {0, 0, 0}, .work_done = 0,
              .signals_seen = 0, .jobs_run = 0 };
  Sim *s = &sim;
  PQueue q;
  memset(&q, 0, sizeof q);
  Ctx ctx = { s, &q };

  Event e1 = { .kind = EV_TICK,   .target = 0 }; e1.u.tick.ticks = 8;
  Event e2 = { .kind = EV_SIGNAL, .target = 1 }; e2.u.sig.signum = 5;
  Event e3 = { .kind = EV_JOB,    .target = 2 }; e3.u.job.prio = 3; e3.u.job.work = 40;
  Event e4 = { .kind = EV_JOB,    .target = 1 }; e4.u.job.prio = 1; e4.u.job.work = 7;
  Event e5 = { .kind = EV_SIGNAL, .target = 0 }; e5.u.sig.signum = 2;

  schedule(&ctx, 1, e1);
  schedule(&ctx, 4, e2);
  schedule(&ctx, 2, e3);
  schedule(&ctx, 9, e4);
  schedule(&ctx, 4, e5);

  printf("seeded %d events\n", q.n);
  while (q.n > 0) {
    Item it = heap_pop(q.heap, &q.n);
    s->now = it.time;
    printf("[%s]", KIND_NAMES[it.ev.kind]);
    CALLBACKS[it.ev.kind](&ctx, &it.ev);
  }
  printf("== done ==\n");
  printf("counters: %ld %ld %ld\n", s->counters[0], s->counters[1], s->counters[2]);
  printf("work=%ld jobs=%d signals=%d seq=%d\n",
         s->work_done, s->jobs_run, s->signals_seen, s->seq);
  return 0;
}
