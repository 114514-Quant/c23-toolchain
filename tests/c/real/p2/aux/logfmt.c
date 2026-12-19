/* logfmt.c - ring storage and formatting for the logging toolkit. */
#include "logfmt.h"

#include <stdio.h>
#include <string.h>

static struct log_entry ring[LOG_RING];
static int ring_next;               /* next slot to fill */
static int ring_size;               /* entries currently stored */
static unsigned next_seq;           /* monotonically increasing */
static int threshold;               /* minimum level that is kept */
static int kept[LOG_LEVELS];        /* entries kept per level */
static int filtered;                /* entries below threshold */

static const char *const level_names[LOG_LEVELS] = {
    "DEBUG", "INFO", "WARN", "ERROR",
};
static const char *const comp_names[LOGC_COMPS] = {
    "net", "disk", "auth", "sched",
};

void log_init(int min_level) {
  ring_next = 0;
  ring_size = 0;
  next_seq = 1;
  threshold = min_level;
  filtered = 0;
  for (int i = 0; i < LOG_LEVELS; i++)
    kept[i] = 0;
  for (int i = 0; i < LOG_RING; i++) {
    ring[i].seq = 0;
    ring[i].level = 0;
    ring[i].comp = 0;
    ring[i].dropped = 0;
    ring[i].text[0] = '\0';
  }
}

const char *log_level_name(int level) {
  if (level < 0 || level >= LOG_LEVELS)
    return "?";
  return level_names[level];
}

const char *comp_name(int comp) {
  if (comp < 0 || comp >= LOGC_COMPS)
    return "?";
  return comp_names[comp];
}

static void store(int level, int comp, const char *fmt, va_list ap) {
  struct log_entry *e = &ring[ring_next];
  e->seq = next_seq;
  e->level = (unsigned char)level;
  e->comp = (unsigned char)comp;
  e->dropped = 0;
  vsnprintf(e->text, sizeof e->text, fmt, ap);
  ring_next = (ring_next + 1) % LOG_RING;
  if (ring_size < LOG_RING)
    ring_size++;
  kept[level]++;
}

unsigned log_vemit(int level, int comp, const char *fmt, va_list ap) {
  unsigned seq = next_seq;
  next_seq++;
  if (level < 0 || level >= LOG_LEVELS || !log_enabled(level, threshold)) {
    filtered++;
    return seq;
  }
  store(level, comp, fmt, ap);
  return seq;
}

unsigned log_emit(int level, int comp, const char *fmt, ...) {
  va_list ap;
  unsigned seq;
  va_start(ap, fmt);
  seq = log_vemit(level, comp, fmt, ap);
  va_end(ap);
  return seq;
}

int log_stored(void) { return ring_size; }

int log_get(int i, struct log_entry *e) {
  if (i < 0 || i >= ring_size)
    return 0;
  /* oldest entry is at (ring_next - ring_size) mod LOG_RING */
  int slot = (ring_next - ring_size + i + LOG_RING * 4) % LOG_RING;
  *e = ring[slot];
  return 1;
}

void log_counts(int counts[LOG_LEVELS], int *dropped) {
  for (int i = 0; i < LOG_LEVELS; i++)
    counts[i] = kept[i];
  *dropped = filtered;
}

void log_dump(void) {
  for (int i = 0; i < ring_size; i++) {
    struct log_entry e;
    if (!log_get(i, &e))
      continue;
    printf("%3u %-5s %-5s %s\n", e.seq, log_level_name(e.level),
           comp_names[e.comp % LOGC_COMPS], e.text);
  }
}

void log_dump_comp(int comp) {
  for (int i = 0; i < ring_size; i++) {
    struct log_entry e;
    if (!log_get(i, &e) || e.comp != (unsigned char)comp)
      continue;
    printf("%3u %-5s %-5s %s\n", e.seq, log_level_name(e.level),
           comp_names[e.comp % LOGC_COMPS], e.text);
  }
}

void log_comp_counts(int counts[LOGC_COMPS]) {
  for (int c = 0; c < LOGC_COMPS; c++)
    counts[c] = 0;
  for (int i = 0; i < ring_size; i++) {
    struct log_entry e;
    if (log_get(i, &e))
      counts[e.comp % LOGC_COMPS]++;
  }
}
