/* wordfreq.c - driver: top-words report over an embedded corpus.
 *
 * Tokenises a fixed text, counts word frequencies in the hash table,
 * sorts by (count desc, word asc) and prints a ranked report with
 * ASCII bars, table statistics and a few direct lookups.
 */
#include <stdio.h>
#include <string.h>

#include "aux/wfreq.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.data-structures lang.prog.sort lang.std.c11-mode lang.decl.struct lang.decl.inline lang.expr.pointer-arith lang.stmt.while

// CFLAGS: -std=c11
// FILES: aux/wfreq.c

static const char *const kCorpus[] = {
    "the shopkeeper's ledger records the sale of salt and the sale of oil;",
    "the ledger also records the rent the shopkeeper pays for the stall.",
    "oil and salt and oil again: the ledger keeps the count of every sale,",
    "and the rent of the stall and the wages the shopkeeper pays.",
    "when the stall opens the shopkeeper counts the salt and counts the oil,",
    "and the ledger records the count and the rent and the wages.",
    "the stall opens at dawn and the ledger opens with it, every day,",
    "a sale of oil is a sale of salt is a sale the ledger keeps;",
    "the stall stands, the ledger grows, and the shopkeeper pays the rent.",
    "the ledger keeps the count; the count keeps the ledger honest.",
    NULL,
};

/* Lower-case one word in place; returns its new length. */
static int fold_word(char *w) {
  int n = 0;
  for (; w[n]; n++)
    if (w[n] >= 'A' && w[n] <= 'Z')
      w[n] = (char)(w[n] - 'A' + 'a');
  return n;
}

/* Split the corpus into words; letters and apostrophes count. */
static void count_corpus(struct wf_table *t) {
  char word[WF_MAXW + 1];
  unsigned line = 1;

  for (int li = 0; kCorpus[li]; li++, line++) {
    const char *p = kCorpus[li];
    while (*p) {
      int n = 0;
      while (*p && !wf_is_word_char(*p))
        p++;
      while (*p && wf_is_word_char(*p) && n < WF_MAXW)
        word[n++] = *p++;
      while (*p && wf_is_word_char(*p))
        p++;                    /* truncate over-long words */
      if (n == 0)
        break;
      word[n] = '\0';
      fold_word(word);
      wf_add(t, word, line);
    }
  }
}

static void print_ranked(const struct wf_table *t, int top) {
  int bar;

  printf("ranked %d of %d entries\n", top, t->used);
  for (int i = 0; i < top && i < t->used; i++) {
    const struct wf_entry *e = &t->entries[i];
    printf("%2d %-14s %2u ", i + 1, e->word, e->count);
    for (bar = 0; bar < (int)e->count; bar++)
      putchar('#');
    putchar('\n');
  }
}

int main(void) {
  static struct wf_table t;
  const struct wf_entry *hit;

  wf_init(&t);
  count_corpus(&t);
  wf_sort(&t);

  print_ranked(&t, 8);
  printf("table: used=%d probes=%d collisions=%d bytes=%d\n", t.used,
         t.probes, t.collisions, t.arena_used);
  {
    unsigned total = wf_total(&t);
    printf("total occurrences=%u top share=%u/1000\n", total,
           t.entries[0].count * 1000 / total);
  }

  hit = wf_find(&t, "the");
  printf("lookup the: %s count=%u first_line=%u\n", hit ? "hit" : "miss",
         hit ? hit->count : 0u, hit ? hit->first_line : 0u);
  hit = wf_find(&t, "shopkeeper's");
  printf("lookup shopkeeper's: %s count=%u\n", hit ? "hit" : "miss",
         hit ? hit->count : 0u);
  hit = wf_find(&t, "zebra");
  printf("lookup zebra: %s\n", hit ? "hit" : "miss");

  /* Every entry, alphabetical tail: the sort is total. */
  printf("tail:");
  for (int i = t.used - 3; i < t.used; i++)
    printf(" %s=%u", t.entries[i].word, t.entries[i].count);
  printf("\n");

  /* First-letter histogram over the ranked table. */
  {
    int letters[26] = {0};
    int singles = 0;
    for (int i = 0; i < t.used; i++) {
      const char *w = t.entries[i].word;
      if (w[0] >= 'a' && w[0] <= 'z')
        letters[w[0] - 'a']++;
      if (t.entries[i].count == 1)
        singles++;
    }
    printf("singles=%d of %d\n", singles, t.used);
    for (int c = 0; c < 26; c++)
      if (letters[c])
        printf("%c:%d ", 'a' + c, letters[c]);
    printf("\n");
  }
  return 0;
}
