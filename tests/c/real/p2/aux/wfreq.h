/* wfreq.h - word frequency counter over a fixed open-addressing table.
 *
 * Words are interned into a static arena; the table stores indices,
 * so entries can be sorted without moving the text.  All storage is
 * caller-owned: no heap, no libc beyond <string.h>.
 */
#ifndef WFREQ_H
#define WFREQ_H

#include <stddef.h>
#include <stdint.h>

#define WF_TABLE 128          /* power of two */
#define WF_TEXT  4096         /* interned word bytes */
#define WF_MAXW  31           /* longest word kept */

struct wf_entry {
  const char *word;           /* interned */
  unsigned count;
  unsigned first_line;
};

struct wf_table {
  struct wf_entry entries[WF_TABLE];
  int used;                   /* occupied slots (no tombstones) */
  int probes;                 /* total probe count, for stats */
  int collisions;             /* inserts that had to probe */
  char arena[WF_TEXT];
  size_t arena_used;
};

/* FNV-1a over the bytes of s, mixed down to the table size. */
static inline unsigned wf_hash(const char *s) {
  unsigned long h = 1469598103934665603UL;
  while (*s) {
    h ^= (unsigned char)*s++;
    h *= 1099511628211UL;
  }
  return (unsigned)(h ^ (h >> 32));
}

void wf_init(struct wf_table *t);

/* Add one occurrence of word (already lower-cased) seen on line. */
void wf_add(struct wf_table *t, const char *word, unsigned line);

/* Look up the entry of word, or NULL. */
const struct wf_entry *wf_find(const struct wf_table *t, const char *word);

/* Sort t->entries[0..t->used) by (count desc, word asc) in place. */
void wf_sort(struct wf_table *t);

/* Total occurrences counted so far (sum of entry counts). */
unsigned wf_total(const struct wf_table *t);

/* Is c an alphabetic word character?  ASCII only. */
static inline int wf_is_word_char(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '\'';
}

#endif
