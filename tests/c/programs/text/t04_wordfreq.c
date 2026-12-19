// FEATURES: lang.prog.text lang.prog.data-structures lang.prog.sort
// MODE: run
// EXIT: 0
// STDIN: t04_wordfreq.in
// ORACLE: none
// Word frequency: a word is a maximal run of ASCII letters and digits. Counts
// every word of stdin in a growing open-addressing hash table, then prints
// "<count> <word>" lines ordered by count descending, then word ascending.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *word;
    long count;
    long used; /* 0 empty, 1 live */
} Slot;

typedef struct {
    Slot *slots;
    size_t cap, live;
} Table;

static unsigned long hash_str(const char *s) {
    unsigned long h = 5381;
    while (*s) h = h * 33 + (unsigned char)*s++;
    return h;
}

static Table *table_new(size_t cap) {
    Table *t = malloc(sizeof *t);
    if (!t) return NULL;
    t->slots = calloc(cap, sizeof *t->slots);
    t->cap = cap;
    t->live = 0;
    if (!t->slots) { free(t); return NULL; }
    return t;
}

static Slot *table_find(Table *t, const char *w) {
    size_t i = hash_str(w) & (t->cap - 1);
    for (;;) {
        Slot *s = &t->slots[i];
        if (!s->used) return s; /* empty slot: not present */
        if (strcmp(s->word, w) == 0) return s;
        i = (i + 1) & (t->cap - 1);
    }
}

static int table_grow(Table *t) {
    size_t old_cap = t->cap, i;
    Slot *old = t->slots;
    t->cap *= 2;
    t->slots = calloc(t->cap, sizeof *t->slots);
    if (!t->slots) { t->slots = old; t->cap = old_cap; return 0; }
    for (i = 0; i < old_cap; i++) {
        if (old[i].used) {
            Slot *s = table_find(t, old[i].word);
            *s = old[i];
        }
    }
    free(old);
    return 1;
}

static int table_add(Table *t, const char *w) {
    Slot *s;
    if ((t->live + 1) * 10 >= t->cap * 7 && !table_grow(t)) return 0;
    s = table_find(t, w);
    if (!s->used) {
        s->word = malloc(strlen(w) + 1);
        if (!s->word) return 0;
        strcpy(s->word, w);
        s->count = 0;
        s->used = 1;
        t->live++;
    }
    s->count++;
    return 1;
}

static int entry_cmp(const Slot *a, const Slot *b) {
    if (a->count != b->count) return a->count > b->count ? -1 : 1;
    return strcmp(a->word, b->word);
}

static void merge_sort(Slot *a, Slot *tmp, size_t lo, size_t hi) {
    size_t mid, i, j, k;
    if (hi - lo < 2) return;
    mid = lo + (hi - lo) / 2;
    merge_sort(a, tmp, lo, mid);
    merge_sort(a, tmp, mid, hi);
    i = lo; j = mid; k = lo;
    while (i < mid && j < hi)
        tmp[k++] = entry_cmp(&a[i], &a[j]) <= 0 ? a[i++] : a[j++];
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi)  tmp[k++] = a[j++];
    for (k = lo; k < hi; k++) a[k] = tmp[k];
}

int main(void) {
    Table *t = table_new(256);
    char word[512];
    size_t wn = 0, i;
    int c;
    if (!t) return 1;
    while ((c = getchar()) != EOF) {
        int alnum = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                    (c >= '0' && c <= '9');
        if (alnum) {
            if (wn + 1 < sizeof word) word[wn++] = (char)c;
        } else if (wn > 0) {
            word[wn] = '\0';
            if (!table_add(t, word)) return 1;
            wn = 0;
        }
    }
    if (wn > 0) {
        word[wn] = '\0';
        if (!table_add(t, word)) return 1;
    }
    {
        Slot *entries = malloc((t->live ? t->live : 1) * sizeof *entries);
        Slot *tmp;
        size_t n = 0;
        if (!entries) return 1;
        for (i = 0; i < t->cap; i++)
            if (t->slots[i].used) entries[n++] = t->slots[i];
        tmp = malloc((n ? n : 1) * sizeof *tmp);
        if (!tmp) return 1;
        merge_sort(entries, tmp, 0, n);
        for (i = 0; i < n; i++)
            printf("%ld %s\n", entries[i].count, entries[i].word);
    }
    return 0;
}
