// p06_basic.c -- a tiny line-numbered BASIC interpreter.
// FEATURES: lang.prog.interpreter lang.prog.data-structures lang.prog.sort
// MODE: run
// EXIT: 0
// ORACLE: any
//
// A miniature classic BASIC: the program is a list of numbered lines, kept
// sorted by line number, executed through a program counter.  Supported
// statements: REM, LET (and bare assignment), PRINT, IF <rel> THEN <line>,
// GOTO, GOSUB/RETURN, FOR/NEXT (frames matched by variable name, inner
// frames discarded when a jump leaves a loop), and END.  The demo program
// computes a gcd, a table of squares, a factorial, and counts the primes
// below 20 with nested FOR loops.

#include <stdio.h>
#include <string.h>

#define MAXLINES 64
#define MAXTEXT  96
#define MAXSTACK 16

typedef struct {
    int  num;                      /* BASIC line number */
    char text[MAXTEXT];            /* statement text */
} Line;

typedef struct {
    int var;                       /* loop variable index 0..25 */
    int limit;                     /* TO limit */
    int resume;                    /* line index after the FOR */
} ForFrame;

static Line    prog[MAXLINES];
static int     nlines;
static int     vars[26];
static int     pc;                 /* index of the line being executed */
static ForFrame loops[MAXSTACK];
static int     fsp;
static int     rstack[MAXSTACK];   /* GOSUB return points */
static int     rsp;

/* ------------------------------------------------------------------ */
/* Expression evaluator: a plain cursor over the statement text.      */

static const char *cur;
static int         parse_err;

static void skipws(void) { while (*cur == ' ' || *cur == '\t') cur++; }

static int expr(void);

static int primary(void) {
    skipws();
    if (*cur == '(') {
        cur++;
        int v = expr();
        skipws();
        if (*cur == ')') cur++;
        return v;
    }
    if (*cur == '-') { cur++; return -primary(); }
    if (*cur >= '0' && *cur <= '9') {
        int v = 0;
        while (*cur >= '0' && *cur <= '9') v = v * 10 + (*cur++ - '0');
        return v;
    }
    if (*cur >= 'A' && *cur <= 'Z') return vars[*cur++ - 'A'];
    parse_err = 1;
    return 0;
}

static int term(void) {
    int v = primary();
    for (;;) {
        skipws();
        if (*cur == '*') { cur++; v *= primary(); }
        else if (*cur == '/') {
            cur++;
            int d = primary();
            v = d ? v / d : 0;
        } else if (*cur == '%') {
            cur++;
            int d = primary();
            v = d ? v % d : 0;
        } else break;
    }
    return v;
}

static int expr(void) {
    int v = term();
    for (;;) {
        skipws();
        if (*cur == '+') { cur++; v += term(); }
        else if (*cur == '-') { cur++; v -= term(); }
        else break;
    }
    return v;
}

static int relexpr(void) {          /* expr relop expr */
    int a = expr();
    skipws();
    enum { EQ, NE, LT, LE, GT, GE } op = EQ;
    if (cur[0] == '<' && cur[1] == '>')      { op = NE; cur += 2; }
    else if (cur[0] == '<' && cur[1] == '=') { op = LE; cur += 2; }
    else if (cur[0] == '>' && cur[1] == '=') { op = GE; cur += 2; }
    else if (cur[0] == '<') { op = LT; cur++; }
    else if (cur[0] == '>') { op = GT; cur++; }
    else if (cur[0] == '=') { cur++; }
    else parse_err = 1;
    if (parse_err) return 0;
    int b = expr();
    switch (op) {
    case NE: return a != b;
    case LT: return a < b;
    case LE: return a <= b;
    case GE: return a >= b;
    case GT: return a > b;
    default: return a == b;
    }
}

/* ------------------------------------------------------------------ */

static int find_line(int num) {
    for (int i = 0; i < nlines; i++)
        if (prog[i].num == num) return i;
    return -1;
}

static int match(const char **p, const char *kw) {
    size_t n = strlen(kw);
    if (strncmp(*p, kw, n) == 0) { *p += n; return 1; }
    return 0;
}

static int parse_num(const char **p) {
    int v = 0;
    while (**p >= '0' && **p <= '9') v = v * 10 + (*(*p)++ - '0');
    return v;
}

/* Execute one statement; return the next line index, or -1 to stop. */
static int step(void) {
    const char *p = prog[pc].text;
    while (*p == ' ' || *p == '\t') p++;

    if (match(&p, "REM")) return pc + 1;

    if (match(&p, "PRINT")) {
        int first = 1;
        for (;;) {
            while (*p == ' ' || *p == '\t') p++;
            if (*p == '\0') break;
            if (*p == '"') {
                if (!first) putchar(' ');
                first = 0;
                p++;
                while (*p && *p != '"') putchar(*p++);
                if (*p == '"') p++;
            } else {
                cur = p;
                parse_err = 0;
                int v = expr();
                if (parse_err) return -1;
                p = cur;
                if (!first) putchar(' ');
                first = 0;
                printf("%d", v);
            }
            while (*p == ' ' || *p == '\t') p++;
            if (*p == ',' || *p == ';') { p++; continue; }
            break;
        }
        putchar('\n');
        return pc + 1;
    }

    if (match(&p, "IF")) {
        while (*p == ' ') p++;
        cur = p;
        parse_err = 0;
        int c = relexpr();
        p = cur;
        if (parse_err) return -1;
        while (*p == ' ') p++;
        if (!match(&p, "THEN")) return -1;
        while (*p == ' ' || *p == '\t') p++;
        int target = parse_num(&p);
        return c ? find_line(target) : pc + 1;
    }

    if (match(&p, "GOTO")) {
        while (*p == ' ') p++;
        return find_line(parse_num(&p));
    }

    if (match(&p, "GOSUB")) {
        while (*p == ' ') p++;
        if (rsp < MAXSTACK) rstack[rsp++] = pc + 1;
        return find_line(parse_num(&p));
    }

    if (match(&p, "RETURN")) return rsp > 0 ? rstack[--rsp] : -1;

    if (match(&p, "FOR")) {
        while (*p == ' ') p++;
        if (*p < 'A' || *p > 'Z') return -1;
        int i = *p++ - 'A';
        while (*p == ' ') p++;
        if (*p == '=') p++;
        cur = p;
        parse_err = 0;
        int start = expr();
        p = cur;
        if (parse_err) return -1;
        while (*p == ' ') p++;
        if (!match(&p, "TO")) return -1;
        cur = p;
        int limit = expr();
        p = cur;
        if (parse_err) return -1;
        vars[i] = start;
        if (start > limit) {           /* loop body never runs: skip it */
            int depth = 1;
            for (int j = pc + 1; j < nlines; j++) {
                if (strncmp(prog[j].text, "FOR", 3) == 0) depth++;
                else if (strncmp(prog[j].text, "NEXT", 4) == 0 && --depth == 0)
                    return j + 1;
            }
            return -1;
        }
        if (fsp < MAXSTACK) {
            loops[fsp].var = i;
            loops[fsp].limit = limit;
            loops[fsp].resume = pc + 1;
            fsp++;
        }
        return pc + 1;
    }

    if (match(&p, "NEXT")) {
        while (*p == ' ') p++;
        if (*p < 'A' || *p > 'Z') return -1;
        int i = *p++ - 'A';
        int fi = -1;
        for (int j = fsp - 1; j >= 0; j--)
            if (loops[j].var == i) { fi = j; break; }
        if (fi < 0) return -1;
        fsp = fi + 1;                  /* drop frames of abandoned inner loops */
        vars[i]++;
        if (vars[i] <= loops[fi].limit) return loops[fi].resume;
        fsp--;
        return pc + 1;
    }

    if (match(&p, "END")) return -1;

    if (match(&p, "LET")) { while (*p == ' ') p++; }

    /* bare assignment:  X = expr */
    if (p[0] >= 'A' && p[0] <= 'Z') {
        int i = p[0] - 'A';
        p++;
        while (*p == ' ') p++;
        if (*p == '=') {
            p++;
            cur = p;
            parse_err = 0;
            vars[i] = expr();
            return parse_err ? -1 : pc + 1;
        }
    }
    return -1;                         /* unknown statement: stop */
}

/* The demo program: a gcd via GOSUB, a table of squares, a factorial, and
   a prime count below 20 using nested FOR loops. */
static const char *src[] = {
    "10 REM tiny basic demo",
    "20 LET A = 12",
    "30 LET B = 18",
    "40 PRINT \"gcd of\"; A; \"and\"; B",
    "50 LET G = A",
    "60 LET H = B",
    "70 GOSUB 500",
    "80 PRINT \"is\"; G",
    "90 FOR I = 1 TO 5",
    "100   PRINT I; \"squared =\"; I * I",
    "110 NEXT I",
    "120 LET F = 1",
    "130 FOR I = 1 TO 6",
    "140   F = F * I",
    "150 NEXT I",
    "160 PRINT \"6! =\"; F",
    "170 GOSUB 600",
    "180 PRINT \"primes below 20:\"; C",
    "190 IF C >= 8 THEN 220",
    "200 PRINT \"few\"",
    "210 GOTO 230",
    "220 PRINT \"plenty\"",
    "230 END",
    "500 REM gcd of G and H",
    "510 IF H = 0 THEN 550",
    "520 LET T = G - G / H * H",
    "530 LET G = H",
    "540 LET H = T",
    "545 GOTO 510",
    "550 RETURN",
    "600 REM count primes below 20 into C",
    "610 LET C = 0",
    "620 FOR N = 2 TO 19",
    "630   LET P = 1",
    "640   FOR D = 2 TO N - 1",
    "650     IF N - N / D * D = 0 THEN 652",
    "651     GOTO 653",
    "652     LET P = 0",
    "653   NEXT D",
    "660   IF P = 0 THEN 680",
    "670   LET C = C + 1",
    "680 NEXT N",
    "690 RETURN",
};

static void load_program(void) {
    nlines = (int)(sizeof src / sizeof src[0]);
    for (int i = 0; i < nlines; i++) {
        const char *s = src[i];
        int num = 0;
        while (*s >= '0' && *s <= '9') num = num * 10 + (*s++ - '0');
        while (*s == ' ') s++;
        size_t n = strlen(s);
        while (n > 0 && s[n - 1] == ' ') n--;
        if (n >= MAXTEXT) n = MAXTEXT - 1;
        prog[i].num = num;
        memcpy(prog[i].text, s, n);
        prog[i].text[n] = '\0';
    }
    /* insertion sort by line number (the source is already nearly sorted) */
    for (int i = 1; i < nlines; i++) {
        Line key;
        memcpy(&key, &prog[i], sizeof key);
        int j = i - 1;
        while (j >= 0 && prog[j].num > key.num) {
            memcpy(&prog[j + 1], &prog[j], sizeof prog[j]);
            j--;
        }
        memcpy(&prog[j + 1], &key, sizeof key);
    }
}

int main(void) {
    load_program();
    pc = 0;
    while (pc >= 0 && pc < nlines) {
        int next = step();
        if (next < 0) break;
        pc = next;
    }
    return 0;
}
