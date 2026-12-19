// FEATURES: lang.prog.text lang.stmt.while lang.expr.relational
// MODE: run
// EXIT: 0
// STDIN: t01_wc.in
// ORACLE: none
// wc(1)-style counting: prints "<newlines> <words> <bytes> <maxlinelen>".
// A word is a maximal run of non-whitespace bytes; newlines are counted like
// wc does (a final line without '\n' does not bump the newline count but its
// length still competes for maxlinelen).
#include <stdio.h>

static int is_space(int c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

int main(void) {
    long lines = 0, words = 0, bytes = 0;
    long cur = 0, maxline = 0;
    int in_word = 0;
    int c;
    while ((c = getchar()) != EOF) {
        bytes++;
        if (c == '\n') {
            lines++;
            if (cur > maxline) maxline = cur;
            cur = 0;
            in_word = 0;
        } else {
            cur++;
            if (is_space(c)) {
                in_word = 0;
            } else if (!in_word) {
                in_word = 1;
                words++;
            }
        }
    }
    if (cur > maxline) maxline = cur;
    printf("%ld %ld %ld %ld\n", lines, words, bytes, maxline);
    return 0;
}
