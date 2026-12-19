// FEATURES: lang.prog.text lang.prog.sort lang.func.recursion
// MODE: run
// EXIT: 0
// STDIN: t03_sortlines.in
// ORACLE: none
// Sorts all lines of stdin lexicographically (byte-wise, like strcmp) with a
// stable merge sort and prints them in order, one per line.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_line(void) {
    size_t cap = 64, n = 0;
    char *buf = malloc(cap);
    int c;
    if (!buf) return NULL;
    c = getchar();
    if (c == EOF) { free(buf); return NULL; }
    while (c != EOF && c != '\n') {
        if (n + 2 > cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); return NULL; }
            buf = nb;
        }
        buf[n++] = (char)c;
        c = getchar();
    }
    buf[n] = '\0';
    return buf;
}

static int line_cmp(const char *a, const char *b) {
    const unsigned char *x = (const unsigned char *)a;
    const unsigned char *y = (const unsigned char *)b;
    while (*x && *x == *y) { x++; y++; }
    return (int)*x - (int)*y;
}

static void merge_sort(char **a, char **tmp, size_t lo, size_t hi) {
    size_t mid, i, j, k;
    if (hi - lo < 2) return;
    mid = lo + (hi - lo) / 2;
    merge_sort(a, tmp, lo, mid);
    merge_sort(a, tmp, mid, hi);
    i = lo; j = mid; k = lo;
    while (i < mid && j < hi)
        tmp[k++] = (line_cmp(a[i], a[j]) <= 0) ? a[i++] : a[j++];
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi)  tmp[k++] = a[j++];
    for (k = lo; k < hi; k++) a[k] = tmp[k];
}

int main(void) {
    char **lines = NULL, **tmp;
    size_t n = 0, cap = 0, i;
    char *ln;
    while ((ln = read_line()) != NULL) {
        if (n == cap) {
            size_t ncap = cap ? cap * 2 : 64;
            char **nl = realloc(lines, ncap * sizeof *nl);
            if (!nl) return 1;
            lines = nl;
            cap = ncap;
        }
        lines[n++] = ln;
    }
    tmp = malloc((n ? n : 1) * sizeof *tmp);
    if (!tmp) return 1;
    merge_sort(lines, tmp, 0, n);
    for (i = 0; i < n; i++)
        printf("%s\n", lines[i]);
    return 0;
}
