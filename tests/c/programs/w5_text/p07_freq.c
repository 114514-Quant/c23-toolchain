// p07_freq.c -- word frequency with a hash table and a merge sort.
// Counts every word of the embedded text (a word is a maximal run of
// letters, digits and apostrophes) in an open-addressing hash table
// keyed by FNV-1a, then sorts the distinct words with a recursive
// merge sort: by count descending, ties broken by ascending bytes.
// Output is one "<count> <word>" line per distinct word, a histogram
// of '#' marks (one per count, capped at 20) and a summary line.

// FEATURES: lang.prog.text lang.prog.data-structures lang.func.recursion

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TBL 64 /* power of two */
#define MAXW 32

typedef struct {
    char word[MAXW];
    int count;
    int used;
} Slot;

static Slot table[TBL];

static unsigned long fnv1a(const char *s) {
    unsigned long h = 1469598103934665603UL;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 1099511628211UL;
    }
    return h;
}

static int is_word_byte(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '\'';
}

static void bump(const char *w) {
    unsigned long h = fnv1a(w) & (TBL - 1);
    while (table[h].used && strcmp(table[h].word, w) != 0)
        h = (h + 1) & (TBL - 1);
    if (!table[h].used) {
        table[h].used = 1;
        strncpy(table[h].word, w, MAXW - 1);
        table[h].word[MAXW - 1] = 0;
        table[h].count = 0;
    }
    table[h].count++;
}

static const char text[] =
    "the cat sat on the mat and the cat looked at the mat "
    "then the dog chased the cat and the cat ran "
    "a mat is not a cat but a cat may sit on a mat";

static void merge_sort(Slot *a, int n) {
    if (n < 2)
        return;
    int m = n / 2;
    merge_sort(a, m);
    merge_sort(a + m, n - m);
    Slot *tmp = malloc((size_t)n * sizeof *tmp);
    int i = 0, j = m, k = 0;
    while (i < m && j < n) {
        /* count desc, word asc */
        int before;
        if (a[i].count != a[j].count)
            before = a[i].count > a[j].count;
        else
            before = strcmp(a[i].word, a[j].word) < 0;
        tmp[k++] = before ? a[i++] : a[j++];
    }
    while (i < m) tmp[k++] = a[i++];
    while (j < n) tmp[k++] = a[j++];
    for (int t = 0; t < n; t++)
        a[t] = tmp[t];
    free(tmp);
}

int main(void) {
    char w[MAXW];
    for (const char *p = text; *p;) {
        if (!is_word_byte((unsigned char)*p)) {
            p++;
            continue;
        }
        int n = 0;
        while (*p && is_word_byte((unsigned char)*p)) {
            if (n < MAXW - 1)
                w[n++] = *p;
            p++;
        }
        w[n] = 0;
        bump(w);
    }
    Slot sorted[TBL];
    int n = 0;
    for (int i = 0; i < TBL; i++)
        if (table[i].used)
            sorted[n++] = table[i];
    merge_sort(sorted, n);
    int total = 0;
    for (int i = 0; i < n; i++) {
        int bar = sorted[i].count > 20 ? 20 : sorted[i].count;
        printf("%4d %-12s ", sorted[i].count, sorted[i].word);
        for (int k = 0; k < bar; k++)
            putchar('#');
        printf("\n");
        total += sorted[i].count;
    }
    printf("distinct %d words %d\n", n, total);
    return 0;
}
