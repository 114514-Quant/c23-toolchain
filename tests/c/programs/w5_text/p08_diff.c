// p08_diff.c -- line-based diff via a longest-common-subsequence table.
// The two input texts are embedded below. The program splits both into
// line arrays, fills the classic LCS dynamic-programming table (lcs[i][j]
// holds the length of the longest common subsequence of a[i..] and
// b[j..]) and then walks the table recursively from the front to emit a
// unified-style report: "  line" for common lines, "< line" for lines
// only in the first text and "> line" for lines only in the second.
// A summary of common/removed/added counts closes the report.

// FEATURES: lang.prog.text lang.func.recursion lang.decl.array-declarator
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>
#include <string.h>

#define MAXL 16
#define LINELEN 64

static const char *text_a =
    "the north wind and the sun\n"
    "disputed which was the stronger\n"
    "when a traveller came along\n"
    "wrapped in a warm cloak\n"
    "not the same ending\n";

static const char *text_b =
    "the north wind and the sun\n"
    "argued about the stronger one\n"
    "when a traveller came along\n"
    "wrapped in a warm cloak\n"
    "at last they agreed to try\n"
    "and the sun won\n";

static char abuf[MAXL][LINELEN], bbuf[MAXL][LINELEN];
static const char *a[MAXL], *b[MAXL];
static int na, nb;
static int lcs[MAXL + 1][MAXL + 1];
static int n_common, n_removed, n_added;

/* Split text into NUL-terminated lines (without the newline). */
static int split_lines(const char *text, char out[][LINELEN], const char **ptr) {
    int n = 0;
    const char *p = text;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        if (len > LINELEN - 1)
            len = LINELEN - 1;
        memcpy(out[n], p, len);
        out[n][len] = 0;
        ptr[n] = out[n];
        n++;
        if (!nl)
            break;
        p = nl + 1;
    }
    return n;
}

static void fill_table(void) {
    for (int i = na - 1; i >= 0; i--)
        for (int j = nb - 1; j >= 0; j--)
            lcs[i][j] = strcmp(a[i], b[j]) == 0
                            ? lcs[i + 1][j + 1] + 1
                            : (lcs[i + 1][j] >= lcs[i][j + 1]
                                   ? lcs[i + 1][j]
                                   : lcs[i][j + 1]);
}

static void emit(int i, int j) {
    if (i >= na && j >= nb)
        return;
    if (i >= na) { /* first text exhausted: everything left is added */
        printf("> %s\n", b[j]);
        n_added++;
        emit(i, j + 1);
    } else if (j >= nb) { /* second text exhausted: rest is removed */
        printf("< %s\n", a[i]);
        n_removed++;
        emit(i + 1, j);
    } else if (strcmp(a[i], b[j]) == 0) {
        printf("  %s\n", a[i]);
        n_common++;
        emit(i + 1, j + 1);
    } else if (lcs[i + 1][j] >= lcs[i][j + 1]) {
        printf("< %s\n", a[i]);
        n_removed++;
        emit(i + 1, j);
    } else {
        printf("> %s\n", b[j]);
        n_added++;
        emit(i, j + 1);
    }
}

int main(void) {
    na = split_lines(text_a, abuf, a);
    nb = split_lines(text_b, bbuf, b);
    fill_table();
    emit(0, 0);
    printf("common %d removed %d added %d\n", n_common, n_removed, n_added);
    return 0;
}
