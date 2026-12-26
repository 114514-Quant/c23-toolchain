// FEATURES: lang.prog.interpreter lang.prog.text lang.func.recursion
// MODE: run
// EXIT: 0
// STDIN: t13_regex.in
// ORACLE: none
// Tiny regex matcher in the style of Rob Pike's matcher, extended with
// '+' and '?'. Supported syntax: literal characters, '.' (any byte),
// 'x*' 'x+' 'x?' on a single-character atom, '^' anchoring the start of the
// line (only as first pattern character) and '$' anchoring the end (only as
// last pattern character). The first input line is the pattern; every
// following line is tested for a match ANYWHERE in the line and prints
// "1" (match) or "0" (no match).
#include <stdio.h>

static int dollar;

static int atom_matches(int atom, int c) {
    return atom == '.' || atom == c;
}

static int match_here(const char *p, const char *s);

static int match_star(const char *p, const char *s) {
    /* p[0] atom, p[1] '*' or '+'; greedy with backtracking */
    const char *t = s;
    while (*t && atom_matches((unsigned char)p[0], (unsigned char)*t)) t++;
    while (t >= s) {
        if (match_here(p + 2, t)) return 1;
        if (t == s) break;
        t--;
    }
    return 0;
}

static int match_plus(const char *p, const char *s) {
    if (*s == '\0' || !atom_matches((unsigned char)p[0], (unsigned char)*s))
        return 0;
    {
        const char *t = s + 1;
        while (*t) {
            if (!atom_matches((unsigned char)p[0], (unsigned char)*t)) break;
            t++;
        }
        while (t > s) {
            if (match_here(p + 2, t)) return 1;
            t--;
        }
    }
    return 0;
}

static int match_quest(const char *p, const char *s) {
    if (p[0] != '\0' && *s && atom_matches((unsigned char)p[0], (unsigned char)*s) &&
        match_here(p + 2, s + 1)) return 1;
    return match_here(p + 2, s);
}

static int match_here(const char *p, const char *s) {
    if (*p == '\0') return dollar ? *s == '\0' : 1;
    if (p[1] == '*' || p[1] == '+') return match_star(p, s);
    if (p[1] == '?') return match_quest(p, s);
    if (*p == '$') return *s == '\0'; /* '$' only valid at pattern end */
    if (*s == '\0') return 0;
    if (!atom_matches(*p, *s)) return 0;
    return match_here(p + 1, s + 1);
}

static int match(const char *p, const char *s, int anchored) {
    if (anchored) return match_here(p, s);
    {
        const char *t = s;
        for (;;) {
            if (match_here(p, t)) return 1;
            if (*t == '\0') return 0;
            t++;
        }
    }
}

int main(void) {
    char pat[512], line[4096];
    size_t pn = 0, n = 0;
    int c, eof = 0, anchored = 0, have_pat = 0;
    while (!eof) {
        c = getchar();
        if (c == EOF) {
            /* a final line without the newline still counts */
            if (have_pat ? n > 0 : pn > 0) c = '\n';
            else break;
        }
        if (c == '\n') {
            if (!have_pat) {
                pat[pn] = '\0';
                if (pn > 0 && pat[0] == '^') {
                    anchored = 1;
                    pn--;
                    for (n = 0; n < pn; n++) pat[n] = pat[n + 1];
                }
                if (pn > 0 && pat[pn - 1] == '$') {
                    dollar = 1;
                    pn--;
                }
                pat[pn] = '\0';
                have_pat = 1;
            } else {
                line[n] = '\0';
                printf("%d\n", match(pat, line, anchored));
                n = 0;
            }
            continue;
        }
        if (!have_pat) {
            if (pn + 1 < sizeof pat) pat[pn++] = (char)c;
        } else {
            if (n + 1 < sizeof line) line[n++] = (char)c;
        }
    }
    return 0;
}
