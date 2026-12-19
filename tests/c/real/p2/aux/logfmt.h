/* logfmt.h - a small structured logging toolkit.
 *
 * Entries are formatted with printf-style conversions into a fixed
 * ring of slots; each entry carries a level, a component id and a
 * sequence number.  Readers can filter by level, dump the ring in a
 * canonical one-line-per-entry form and ask for per-level counters.
 */
#ifndef LOGFMT_H
#define LOGFMT_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

enum log_level {
  LOG_DEBUG = 0,
  LOG_INFO = 1,
  LOG_WARN = 2,
  LOG_ERROR = 3,
  LOG_LEVELS = 4
};

/* A component is a small integer; names live in a table. */
enum log_comp {
  LOGC_NET = 0,
  LOGC_DISK,
  LOGC_AUTH,
  LOGC_SCHED,
  LOGC_COMPS = 4
};

struct log_entry {
  unsigned seq;
  unsigned char level;
  unsigned char comp;
  int dropped;
  char text[96];
};

#define LOG_RING 8

/* Initialise the sink; threshold is the minimum level that is kept. */
void log_init(int threshold);

/* Emit one entry; returns the sequence number assigned to it. */
unsigned log_emit(int level, int comp, const char *fmt, ...)
    __attribute__((format(printf, 3, 4)));

/* Same as log_emit but with an explicit va_list. */
unsigned log_vemit(int level, int comp, const char *fmt, va_list ap);

/* Number of entries currently stored (0 .. LOG_RING). */
int log_stored(void);

/* Copy entry i (oldest first) into *e; returns 0 when out of range. */
int log_get(int i, struct log_entry *e);

/* Per-level counters since init; *dropped accumulates filtered entries. */
void log_counts(int counts[LOG_LEVELS], int *dropped);

/* Dump the ring oldest-first in the canonical textual form. */
void log_dump(void);

/* Canonical one-line rendering used by both dump and tests. */
const char *log_level_name(int level);

/* Name of a component id ("net", "disk", ...). */
const char *comp_name(int comp);

/* Dump only entries of one component, oldest first. */
void log_dump_comp(int comp);

/* Entries kept per component since init (LOGC_COMPS counters). */
void log_comp_counts(int counts[LOGC_COMPS]);

static inline int log_enabled(int level, int threshold) {
  return level >= threshold;
}

#endif
