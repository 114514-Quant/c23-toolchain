// p05_regex.c -- a tiny regex engine (recursive backtracking matcher).
// FEATURES: lang.prog.interpreter lang.func.recursion lang.expr.conditional
// MODE: run
// EXIT: 0
// ORACLE: any
//
// Supported syntax: 'c' literal, '.' any char, '^' and '$' anchors, 'x*'
// 'x+' 'x?' quantifiers, '[abc]' / '[a-z]' classes with leading '^'
// negation, '\x' escapes, and top-level "a|b" alternation.  For every
// (pattern, subject) pair in the fixed table the engine prints the match
// result and the matched substring (earliest leftmost match).

#include <stdio.h>
#include <string.h>

static const char *s_end;   /* subject end */
static const char *m_end;   /* end of the successful match */

/* length of one pattern element (char, escape, or class) */
static int elem_len(const char *pat) {
    if (pat[0] == '\\' && pat[1]) return 2;
    if (pat[0] == '[') {
        const char *q = pat + 1;
        if (*q == '^') q++;
        if (*q == ']') q++;          /* literal ] first in class */
        while (*q && *q != ']') q++;
        if (*q == ']') q++;
        return (int)(q - pat);
    }
    return 1;
}

/* does character c match the element at pat? */
static int match_elem(char c, const char *pat) {
    if (pat[0] == '\\' && pat[1]) return c == pat[1];
    if (pat[0] == '.') return 1;
    if (pat[0] == '[') {
        const char *q = pat + 1;
        int neg = 0, found = 0;
        if (*q == '^') { neg = 1; q++; }
        if (*q == ']') {
            if (c == ']') found = 1;
            q++;
        }
        while (*q && *q != ']') {
            if (q[1] == '-' && q[2] && q[2] != ']') {
                if (c >= q[0] && c <= q[2]) found = 1;
                q += 3;
            } else {
                if (c == q[0]) found = 1;
                q++;
            }
        }
        return neg ? !found : found;
    }
    return c == pat[0];
}

/* match pattern at position s; returns 1 on success */
static int match_here(const char *s, const char *pat) {
    if (*pat == 0) {
        m_end = s;
        return 1;
    }
    int elen = elem_len(pat);
    char q = pat[elen];   /* quantifier following the element, or NUL */
    if (q == '*' || q == '+' || q == '?') {
        int min = (q == '+') ? 1 : 0;
        int max = (q == '?') ? 1 : (int)(s_end - s);
        int n = 0;
        while (n < max && s + n < s_end && match_elem(s[n], pat)) n++;
        if (n < min) return 0;
        const char *rest = pat + elen + 1;
        for (int i = n; i >= min; i--)
            if (match_here(s + i, rest)) return 1;
        return 0;
    }
    if (*pat == '$' && pat[1] == 0) {
        if (s != s_end) return 0;
        m_end = s;
        return 1;
    }
    if (s >= s_end) return 0;
    if (!match_elem(s[0], pat)) return 0;
    return match_here(s + 1, pat + elen);
}

/* search for the leftmost match of pat in str; returns match span */
static int match_at(const char *str, const char *pat, const char **ms, const char **me) {
    s_end = str + strlen(str);
    const char *branch = pat;
    while (1) {
        /* find the next top-level '|' (not inside a class or escape) */
        const char *bar = 0;
        int in_class = 0;
        for (const char *q = branch; *q; q++) {
            if (*q == '\\' && q[1]) { q++; continue; }
            if (*q == '[') { in_class = 1; continue; }
            if (*q == ']' && in_class) { in_class = 0; continue; }
            if (*q == '|' && !in_class) { bar = q; break; }
        }
        const char *bend = bar ? bar : branch + strlen(branch);
        /* copy the branch into a bounded buffer so it is NUL-terminated */
        char buf[64];
        int bl = (int)(bend - branch);
        if (bl > 62) bl = 62;
        memcpy(buf, branch, bl);
        buf[bl] = 0;
        const char *pp = buf;
        int anchored = 0;
        if (*pp == '^') { anchored = 1; pp++; }
        for (const char *st = str; ; st++) {
            if (match_here(st, pp)) {
                *ms = st;
                *me = m_end;
                return 1;
            }
            if (anchored || st >= s_end) break;
        }
        if (!bar) return 0;
        branch = bar + 1;
    }
}

int main(void) {
    static const struct { const char *pat, *str; } cases[] = {
        { "abc", "xxabcyy" },
        { "a.c", "abc" },
        { "a*b", "aaab" },
        { "a+b", "b" },
        { "a+b", "aab" },
        { "ab?c", "ac" },
        { "ab?c", "abc" },
        { "^foo", "foobar" },
        { "^foo", "barfoo" },
        { "bar$", "foobar" },
        { "bar$", "barfoo" },
        { "[abc]+", "xxabccyy" },
        { "[^abc]+", "aaaXYZaaa" },
        { "[a-z]+", "ABC123def" },
        { "a|b", "zzz" },
        { "cat|dog", "hotdog" },
        { "x*y", "y" },
        { "3+7", "983777" },
        { "q", "abc" },
        { "^a*b*c$", "abbbc" },
    };
    int n = (int)(sizeof(cases) / sizeof(cases[0]));
    for (int i = 0; i < n; i++) {
        const char *ms = 0, *me = 0;
        if (match_at(cases[i].str, cases[i].pat, &ms, &me))
            printf("%-2d MATCH  [%.*s]\n", i, (int)(me - ms), ms);
        else
            printf("%-2d NOMATCH\n", i);
    }
    return 0;
}
