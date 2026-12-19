// p01_grep.c -- mini grep: fixed-string search over a small corpus.
// FEATURES: lang.prog.text lang.func.main-args lang.expr.relational
// MODE: run
// EXIT: 0
// ARGS: an
// ORACLE: any
//
// Prints every corpus line that contains the command-line pattern as
// "<lineno>:<line>" (1-based), followed by a "hits <k> of <n>" summary.
// The match is a plain byte-substring search done with strstr, so there
// is no regex and no case folding: a line matches iff the pattern is
// embedded anywhere inside it.

#include <stdio.h>
#include <string.h>

static const char *corpus[] = {
    "the quick brown fox jumps over the lazy dog",
    "a man, a plan, a canal: panama",
    "the answer is 42, but what was the question?",
    "banana boats float on calm blue water",
    "grumpy wizards make toxic brew for the elf queen",
    "pack my box with five dozen liquor jugs",
    "an old silent pond",
    "sphinx of black quartz, judge my vow",
    "how vexingly quick daft zebras jump",
    "the five boxing wizards jump quickly",
    "bright vixens jump; dozy fowl quack",
    "jackdaws love my big sphinx of quartz",
    "crazy fredrick bought many very exquisite opal jewels",
    "we must all hang together, or assuredly we shall all hang apart",
    "the canal in panama is an amazing feat of engineering",
    "a quick movement of the enemy will jeopardize six gunboats",
    "all that glitters is not gold",
    "an apple a day keeps the doctor away",
    "an honest man is the noblest work of god",
    "the panama canal joins two oceans",
    "many a true word is spoken in jest",
};

#define NLINES ((int)(sizeof corpus / sizeof corpus[0]))

/* Count non-overlapping occurrences of pat inside line. */
static int count_in(const char *line, const char *pat) {
    int n = 0;
    const char *p = line;
    while ((p = strstr(p, pat)) != NULL) {
        n++;
        p++; /* advance one byte so adjacent hits are still found */
    }
    return n;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        printf("usage: p01_grep PATTERN\n");
        return 1;
    }
    const char *pat = argv[1];
    int hits = 0;
    int total_occ = 0;
    for (int i = 0; i < NLINES; i++) {
        int k = count_in(corpus[i], pat);
        if (k > 0) {
            printf("%d:%s\n", i + 1, corpus[i]);
            hits++;
            total_occ += k;
        }
    }
    printf("hits %d of %d\n", hits, NLINES);
    printf("occurrences %d\n", total_occ);
    /* report the longest matching line, ties won by the first */
    const char *best = NULL;
    for (int i = 0; i < NLINES; i++)
        if (strstr(corpus[i], pat) != NULL &&
            (best == NULL || strlen(corpus[i]) > strlen(best)))
            best = corpus[i];
    if (best != NULL)
        printf("longest %d %s\n", (int)strlen(best), best);
    return 0;
}