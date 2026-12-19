/* wfreq.c - open-addressing table and interning arena. */
#include "wfreq.h"

#include <string.h>

void wf_init(struct wf_table *t) {
  memset(t, 0, sizeof *t);
}

static const char *intern(struct wf_table *t, const char *word) {
  size_t len = strlen(word);
  char *dst;

  if (t->arena_used + len + 1 > sizeof t->arena)
    return 0;                   /* arena exhausted: caller treats as full */
  dst = t->arena + t->arena_used;
  memcpy(dst, word, len + 1);
  t->arena_used += len + 1;
  return dst;
}

void wf_add(struct wf_table *t, const char *word, unsigned line) {
  unsigned mask = WF_TABLE - 1;
  unsigned slot = wf_hash(word) & mask;

  for (;;) {
    struct wf_entry *e = &t->entries[slot];
    t->probes++;
    if (e->word == 0) {
      e->word = intern(t, word);
      if (e->word == 0)
        return;                 /* arena full: drop silently */
      e->count = 1;
      e->first_line = line;
      t->used++;
      return;
    }
    if (strcmp(e->word, word) == 0) {
      e->count++;
      return;
    }
    t->collisions++;
    slot = (slot + 1) & mask;   /* linear probing */
  }
}

const struct wf_entry *wf_find(const struct wf_table *t, const char *word) {
  /* Linear scan: works both on the fresh (scattered) layout and after
   * wf_sort compacts occupied slots to the front. */
  for (int i = 0; i < WF_TABLE; i++) {
    const struct wf_entry *e = &t->entries[i];
    if (e->word != 0 && strcmp(e->word, word) == 0)
      return e;
  }
  return 0;
}

/* Total occurrences counted so far. */
unsigned wf_total(const struct wf_table *t) {
  unsigned sum = 0;
  for (int i = 0; i < WF_TABLE; i++)
    if (t->entries[i].word)
      sum += t->entries[i].count;
  return sum;
}

/* Merge sort by (count desc, word asc); stable for equal keys. */
static void merge(struct wf_entry *dst, const struct wf_entry *a, int na,
                  const struct wf_entry *b, int nb) {
  int i = 0, j = 0, k = 0;

  while (i < na && j < nb) {
    int take_a;
    if (a[i].count != b[j].count)
      take_a = a[i].count > b[j].count;
    else
      take_a = strcmp(a[i].word, b[j].word) <= 0;
    dst[k++] = take_a ? a[i++] : b[j++];
  }
  while (i < na)
    dst[k++] = a[i++];
  while (j < nb)
    dst[k++] = b[j++];
}

void wf_sort(struct wf_table *t) {
  static struct wf_entry tmp[WF_TABLE];
  static struct wf_entry half[WF_TABLE];
  struct wf_entry *src = t->entries;
  int n = 0;

  /* Occupied slots are scattered by the hash; compact them to the front
   * (slot order) and clear the tail so lookups still terminate. */
  for (int i = 0; i < WF_TABLE; i++)
    if (src[i].word)
      src[n++] = src[i];
  for (int i = n; i < WF_TABLE; i++)
    src[i] = (struct wf_entry){0};
  t->used = n;

  for (int width = 1; width < n; width *= 2) {
    for (int lo = 0; lo < n; lo += 2 * width) {
      int mid = lo + width < n ? lo + width : n;
      int hi = lo + 2 * width < n ? lo + 2 * width : n;
      int na = mid - lo, nb = hi - mid;
      for (int i = 0; i < na; i++)
        half[i] = src[lo + i];
      merge(tmp + lo, half, na, src + mid, nb);
    }
    for (int i = 0; i < n; i++)
      src[i] = tmp[i];
  }
}
