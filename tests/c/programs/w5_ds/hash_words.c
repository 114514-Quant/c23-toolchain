// FEATURES: lang.prog.data-structures lang.prog.text lang.decl.struct lang.expr.subscript
// MODE: run
// EXIT: 0
// ORACLE: any
/* Separate-chaining hash map keyed by C strings, with doubling rehash.
 *
 * FNV-1a spreads the words over the buckets; when the load factor passes 1
 * the table doubles and every entry is relinked.  The driver counts the
 * words of a fixed text, reports the most frequent ones in a canonical
 * order, deletes a few words and prints the table statistics. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Entry {
    const char *key;
    unsigned hash;
    int count;
    struct Entry *next;
} Entry;

static Entry *heads[64];
static unsigned nbuckets = 8;
static int nentries, rehashes, maxchain;

static unsigned fnv1a(const char *s) {
    unsigned h = 2166136261u;
    for (const char *p = s; *p; p++) {
        h ^= (unsigned char)*p;
        h *= 16777619u;
    }
    return h;
}

static void rehash(void) {
    Entry *keep[64];
    int k = 0;
    for (unsigned b = 0; b < nbuckets; b++)
        while (heads[b]) {
            Entry *e = heads[b];
            heads[b] = e->next;
            keep[k++] = e;
        }
    nbuckets *= 2u;
    rehashes++;
    for (int i = 0; i < k; i++) {
        Entry *e = keep[i];
        unsigned b = e->hash & (nbuckets - 1u);
        e->next = heads[b];
        heads[b] = e;
    }
}

static void add(const char *w) {
    unsigned h = fnv1a(w);
    unsigned b = h & (nbuckets - 1u);
    for (Entry *e = heads[b]; e; e = e->next)
        if (e->hash == h && strcmp(e->key, w) == 0) {
            e->count++;
            return;
        }
    Entry *e = malloc(sizeof *e);
    if (!e)
        exit(1);
    e->key = w;
    e->count = 1;
    e->hash = h;
    e->next = heads[b];
    heads[b] = e;
    nentries++;
    if (nentries > (int)nbuckets)
        rehash();
}

static int remove_word(const char *w) {
    unsigned h = fnv1a(w);
    for (unsigned b = 0; b < nbuckets; b++)
        for (Entry **pp = &heads[b]; *pp; pp = &(*pp)->next)
            if ((*pp)->hash == h && strcmp((*pp)->key, w) == 0) {
                Entry *dead = *pp;
                *pp = dead->next;
                nentries--;
                free(dead);
                return 1;
            }
    return 0;
}

int main(void) {
    static const char *text[] = {
        "the", "quick", "brown", "fox", "jumps", "over", "the", "lazy", "dog",
        "the", "dog", "barks", "and", "the", "fox", "runs", "through", "the",
        "forest", "while", "the", "lazy", "dog", "sleeps", "and", "the", "quick",
        "fox", "rests", "a", "hash", "map", "counts", "every", "word", "the",
        "map", "grows", "and", "every", "word", "keeps", "its", "count", "the",
        "end", "of", "the", "words"
    };
    unsigned nwords = (unsigned)(sizeof text / sizeof text[0]);
    for (unsigned i = 0; i < nwords; i++)
        add(text[i]);

    /* chain statistics */
    int total = 0;
    maxchain = 0;
    for (unsigned b = 0; b < nbuckets; b++) {
        int len = 0;
        for (Entry *e = heads[b]; e; e = e->next)
            len++;
        total += len;
        if (len > maxchain)
            maxchain = len;
    }
    printf("words=%u entries=%d buckets=%u maxchain=%d rehashes=%d\n",
           nwords, total, nbuckets, maxchain, rehashes);

    /* canonical ranking: count desc, then name */
    Entry *all[64];
    int k = 0;
    for (unsigned b = 0; b < 64u && b < nbuckets; b++)
        for (Entry *e = heads[b]; e; e = e->next)
            all[k++] = e;
    for (int i = 1; i < k; i++) {
        Entry *key = all[i];
        int j = i - 1;
        while (j >= 0 && (all[j]->count < key->count ||
                          (all[j]->count == key->count && strcmp(all[j]->key, key->key) > 0))) {
            all[j + 1] = all[j];
            j--;
        }
        all[j + 1] = key;
    }
    for (int i = 0; i < 10 && i < k; i++)
        printf("%d. %s x%d\n", i + 1, all[i]->key, all[i]->count);

    remove_word("and");
    remove_word("of");
    remove_word("a");
    remove_word("end");
    printf("after entries=%d buckets=%u\n", nentries, nbuckets);

    /* re-collect and re-rank from the live buckets */
    k = 0;
    for (unsigned b = 0; b < 64u && b < nbuckets; b++)
        for (Entry *e = heads[b]; e; e = e->next)
            all[k++] = e;
    for (int i = 1; i < k; i++) {
        Entry *key = all[i];
        int j = i - 1;
        while (j >= 0 && (all[j]->count < key->count ||
                          (all[j]->count == key->count && strcmp(all[j]->key, key->key) > 0))) {
            all[j + 1] = all[j];
            j--;
        }
        all[j + 1] = key;
    }
    for (int i = 0; i < 5 && i < k; i++)
        printf("%d. %s x%d\n", i + 1, all[i]->key, all[i]->count);
    return 0;
}
