// p02_xlate.c -- tr(1)-style character translation.
// Every byte of the input text that appears in set1 ("a-m") is rewritten
// to the byte at the same position of set2 ("A-M"); the last entry of
// set2 repeats when it is shorter, exactly like tr. Sets understand
// ranges (a-z, 0-9) and the escapes \n, \t and \\. The program prints
// the translated text between two marker lines and then how many bytes
// were rewritten.
// FEATURES: lang.prog.text lang.stmt.switch lang.expr.pointer-arith
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>
#include <string.h>

/* Parse one set expression into out[0..255]; returns the number of
 * entries stored, or -1 on a malformed expression. */
static int expand_set(const char *s, unsigned char *out) {
    int n = 0;
    while (*s) {
        unsigned char c = (unsigned char)*s;
        if (c == '\\' && (s[1] == 'n' || s[1] == 't' || s[1] == '\\')) {
            c = s[1] == 'n' ? '\n' : s[1] == 't' ? '\t' : '\\';
            s += 2;
        } else {
            s++;
        }
        if (*s == '-' && s[1]) {
            unsigned char hi = (unsigned char)s[1];
            s += 2;
            if (hi < c)
                return -1;
            for (unsigned char d = c; d <= hi; d++) {
                if (n >= 256)
                    return -1;
                out[n++] = d;
            }
        } else {
            out[n++] = c;
        }
    }
    return n;
}

static const char text[] =
    "the mad hatter poured tea for the march hare\n"
    "eleven jolly sailors danced on the deck\n"
    "calm waters make a happy crew\n";

int main(void) {
    /* The sets are hard-wired here instead of argv so the test stays
     * deterministic on runners that pass no extra arguments. */
    const char *s1 = "a-m";
    const char *s2 = "A-M";
    unsigned char from[256], to[256];
    int n1 = expand_set(s1, from);
    int n2 = expand_set(s2, to);
    if (n1 < 0 || n2 < 0) {
        printf("bad set\n");
        return 1;
    }
    unsigned char map[256];
    for (int i = 0; i < 256; i++)
        map[i] = (unsigned char)i;
    for (int i = 0; i < n1; i++)
        map[from[i]] = to[i < n2 ? i : n2 - 1];
    int changed = 0;
    printf("----\n");
    for (const char *p = text; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (map[c] != c)
            changed++;
        putchar(map[c]);
    }
    printf("----\n");
    printf("changed %d\n", changed);
    /* per-source-byte usage table for the mapped entries */
    int used[256];
    for (int i = 0; i < 256; i++)
        used[i] = 0;
    for (const char *p = text; *p; p++)
        used[(unsigned char)*p]++;
    for (int i = 0; i < n1; i++) {
        unsigned char c = from[i];
        if (used[c] > 0)
            printf("%c->%c %d\n", c, map[c], used[c]);
    }
    return 0;
}
