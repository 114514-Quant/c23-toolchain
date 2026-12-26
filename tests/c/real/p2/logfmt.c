/* logfmt.c - driver: a service emitting structured log lines.
 *
 * Runs three phases with different thresholds, lets the ring wrap,
 * checks that filtered entries never enter the ring, and prints the
 * canonical dump plus per-level counters after each phase.
 */
#include "aux/logfmt.h"

#include <stdio.h>

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.text lang.std.c11-mode lang.func.varargs lang.decl.struct lang.decl.enum lang.decl.attributes lang.decl.inline
// CFLAGS: -std=c11
// FILES: aux/logfmt.c

static void dump_phase(const char *name) {
  int counts[LOG_LEVELS];
  int dropped;

  printf("== %s ==\n", name);
  log_dump();
  log_counts(counts, &dropped);
  printf("counts:");
  for (int i = 0; i < LOG_LEVELS; i++)
    printf(" %s=%d", log_level_name(i), counts[i]);
  printf(" dropped=%d stored=%d\n", dropped, log_stored());
}

/* Out-of-range reads must fail cleanly, in-range reads must round-trip. */
static void check_bounds(void) {
  struct log_entry e;
  int stored = log_stored();
  int g_neg = log_get(-1, &e);
  int g_last = log_get(stored, &e);
  int g_first = log_get(0, &e);
  unsigned seq0 = g_first ? e.seq : 0u;

  printf("bounds: get(-1)=%d get(%d)=%d get(0)=%d seq=%u\n", g_neg,
         stored, g_last, g_first, seq0);
}

int main(void) {
  /* Phase 1: everything is kept, the ring does not wrap yet. */
  log_init(LOG_DEBUG);
  log_emit(LOG_DEBUG, LOGC_NET, "listen on %s:%d", "0.0.0.0", 8080);
  log_emit(LOG_INFO, LOGC_DISK, "wal rotated after %d writes", 4096);
  log_emit(LOG_WARN, LOGC_AUTH, "token for uid %u expires in %d min", 1042u,
           14);
  log_emit(LOG_ERROR, LOGC_SCHED, "job %s failed after %d ms", "gc-mark", 812);
  printf("phase 1 (threshold DEBUG)\n");
  dump_phase("ring");

  /* Phase 2: threshold INFO hides the debug line; ring wraps. */
  log_init(LOG_INFO);
  for (int i = 0; i < 6; i++)
    log_emit(LOG_INFO, LOGC_NET, "conn %d accepted", 100 + i);
  log_emit(LOG_DEBUG, LOGC_NET, "keepalive tick %d", 7);
  log_emit(LOG_ERROR, LOGC_NET, "read failed at sector %d", 31);
  printf("phase 2 (threshold INFO, wrapped)\n");
  dump_phase("ring");

  /* Phase 3: long text is truncated to the slot, never overruns. */
  log_init(LOG_WARN);
  log_emit(LOG_WARN, LOGC_SCHED,
           "slow query '%s' took %d ms",
           "select id, name, payload from events where kind = 'tick'", 4321);
  log_emit(LOG_INFO, LOGC_AUTH, "ok");
  printf("phase 3 (truncation)\n");
  dump_phase("ring");

  /* Phase 4: percent signs and empty messages survive formatting. */
  log_init(LOG_DEBUG);
  log_emit(LOG_INFO, LOGC_DISK, "100%% of %d blocks synced", 128);
  log_emit(LOG_INFO, LOGC_AUTH, "%s", "");
  log_emit(LOG_WARN, LOGC_NET, "retry %d of %d", 2, 5);
  log_emit(LOG_ERROR, LOGC_NET, "gave up after %d attempts", 5);
  printf("phase 4 (formatting)\n");
  dump_phase("ring");

  /* Phase 5: the ring keeps exactly the newest LOG_RING entries. */
  log_init(LOG_DEBUG);
  for (int i = 1; i <= 11; i++)
    log_emit(LOG_INFO, LOGC_SCHED, "tick %02d", i);
  printf("phase 4 (wrap-around, stored=%d)\n", log_stored());
  dump_phase("ring");

  check_bounds();

  /* Phase 6: per-component view of the same ring. */
  printf("phase 5 (per component)\n");
  {
    int comps[LOGC_COMPS];
    log_comp_counts(comps);
    for (int c = 0; c < LOGC_COMPS; c++) {
      printf("-- %s: %d\n", comp_name(c), comps[c]);
      log_dump_comp(c);
    }
  }
  return 0;
}
