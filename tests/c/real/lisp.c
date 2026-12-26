// FEATURES: lang.prog.interpreter lang.func.recursion lang.decl.struct lang.init.designated lang.expr.conditional lang.stmt.switch
// A small Lisp interpreter: reader, printer and evaluator over a cell arena,
// with interned symbols, association-list environments, lexically captured
// closures, variadic arithmetic and the special forms quote/if/define/
// lambda/let.  The harness runs a suite of programs whose results are fixed
// by the language semantics and compares the printed s-expressions against
// the expected strings.  Exit status is 0 only when every program produces
// the expected result.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

enum { T_NIL, T_NUM, T_SYM, T_PAIR, T_CLOS, T_SUBR };

typedef struct {
  unsigned char t;
  long a, b, c;
} cell;

#define ARENA 262144
#define MAX_SYMS 256
#define MAX_TOK 64

static cell cells[ARENA];
static int ncells = 1;              /* cell 0 is nil */
static char symtab[MAX_SYMS][MAX_TOK];
static int nsyms;

#define NIL 0
#define CAR(i) (cells[i].a)
#define CDR(i) (cells[i].b)

static long sym_quote, sym_if, sym_define, sym_lambda, sym_let, sym_t, sym_nil;
static long global_env;

static long intern(const char *s) {
  int i;
  for (i = 0; i < nsyms; i++)
    if (strcmp(symtab[i], s) == 0)
      return i;
  if (nsyms >= MAX_SYMS) {
    printf("symbol table full\n");
    exit(1);
  }
  strncpy(symtab[nsyms], s, MAX_TOK - 1);
  symtab[nsyms][MAX_TOK - 1] = 0;
  return nsyms++;
}

static long alloc(unsigned char t, long a, long b, long c) {
  if (ncells >= ARENA) {
    printf("arena exhausted\n");
    exit(1);
  }
  cells[ncells].t = t;
  cells[ncells].a = a;
  cells[ncells].b = b;
  cells[ncells].c = c;
  return ncells++;
}

static long cons(long car, long cdr) {
  return alloc(T_PAIR, car, cdr, 0);
}

/* ---------------- reader ---------------- */

static const char *rd;

static void skip_ws(void) {
  while (*rd == ' ' || *rd == '\t' || *rd == '\n' || *rd == '\r')
    rd++;
}

static long parse_expr(void) {
  skip_ws();
  if (*rd == '\'') {
    rd++;
    return cons(alloc(T_SYM, sym_quote, 0, 0), cons(parse_expr(), NIL));
  }
  if (*rd == '(') {
    long head = NIL, tail = NIL;
    rd++;
    skip_ws();
    while (*rd && *rd != ')') {
      long e = parse_expr();
      long node = cons(e, NIL);
      if (head == NIL)
        head = node;
      else
        CDR(tail) = node;
      tail = node;
      skip_ws();
    }
    if (*rd == ')')
      rd++;
    return head;
  }
  {
    char buf[MAX_TOK];
    int n = 0;
    const char *p;
    long v = 0;
    int neg = 0, isnum = 1;
    while (*rd && *rd != ' ' && *rd != '\t' && *rd != '\n' && *rd != '\r' &&
           *rd != '(' && *rd != ')' && *rd != '\'') {
      if (n < MAX_TOK - 1)
        buf[n++] = *rd;
      rd++;
    }
    buf[n] = 0;
    p = buf;
    if (*p == '-') {
      neg = 1;
      p++;
    } else if (*p == '+') {
      p++;
    }
    if (!*p)
      isnum = 0;
    for (; *p; p++) {
      if (*p >= '0' && *p <= '9')
        v = v * 10 + (*p - '0');
      else {
        isnum = 0;
        break;
      }
    }
    if (isnum)
      return alloc(T_NUM, neg ? -v : v, 0, 0);
    return alloc(T_SYM, intern(buf), 0, 0);
  }
}

/* ---------------- printer ---------------- */

static void pcell(long c, char *out, int *n) {
  int i, m = 0;
  char tmp[24];
  unsigned long u;
  const char *s;
  switch (cells[c].t) {
  case T_NIL:
    out[(*n)++] = 'n';
    out[(*n)++] = 'i';
    out[(*n)++] = 'l';
    break;
  case T_NUM:
    u = cells[c].a < 0 ? (unsigned long)(-(cells[c].a + 1)) + 1ul
                       : (unsigned long)cells[c].a;
    while (u) {
      tmp[m++] = (char)('0' + (int)(u % 10));
      u /= 10;
    }
    if (cells[c].a < 0)
      out[(*n)++] = '-';
    if (m == 0)
      out[(*n)++] = '0';
    for (i = m - 1; i >= 0; i--)
      out[(*n)++] = tmp[i];
    break;
  case T_SYM:
    s = symtab[cells[c].a];
    while (*s)
      out[(*n)++] = *s++;
    break;
  case T_PAIR:
    out[(*n)++] = '(';
    for (;;) {
      pcell(CAR(c), out, n);
      c = CDR(c);
      if (cells[c].t == T_NIL)
        break;
      if (cells[c].t != T_PAIR) {
        out[(*n)++] = ' ';
        out[(*n)++] = '.';
        out[(*n)++] = ' ';
        pcell(c, out, n);
        break;
      }
      out[(*n)++] = ' ';
    }
    out[(*n)++] = ')';
    break;
  default:
    out[(*n)++] = '#';
    break;
  }
}

/* ---------------- evaluator ---------------- */

static long eval_expr(long e, long env);
static long sym_t_cell;

static long env_lookup(long env, long sym) {
  long e = env;
  while (e != NIL) {
    if (cells[CAR(CAR(e))].a == sym)
      return CDR(CAR(e));
    e = CDR(e);
  }
  if (env != global_env) {
    e = global_env;
    while (e != NIL) {
      if (cells[CAR(CAR(e))].a == sym)
        return CDR(CAR(e));
      e = CDR(e);
    }
  }
  printf("unbound symbol: %s\n", symtab[sym]);
  exit(1);
}

static long eval_body(long e, long env) {
  long v = NIL;
  while (e != NIL) {
    v = eval_expr(CAR(e), env);
    e = CDR(e);
  }
  return v;
}

static long apply(long fn, long args) {
  long a1 = args != NIL ? CAR(args) : NIL;
  long a2 = (args != NIL && CDR(args) != NIL) ? CAR(CDR(args)) : NIL;
  if (cells[fn].t == T_SUBR) {
    switch ((int)cells[fn].a) {
    case 0: return cons(a1, a2);
    case 1: return cells[a1].t == T_PAIR ? CAR(a1) : NIL;
    case 2: return cells[a1].t == T_PAIR ? CDR(a1) : NIL;
    case 3: return cells[a1].t == T_PAIR ? NIL : sym_t_cell;
    case 4: return a1 == NIL ? sym_t_cell : NIL;
    case 5: return cells[a1].t == T_PAIR ? sym_t_cell : NIL;
    case 6: {
      long s = 0;
      for (; args != NIL; args = CDR(args)) s += cells[CAR(args)].a;
      return alloc(T_NUM, s, 0, 0);
    }
    case 7: {
      long s = 1;
      for (; args != NIL; args = CDR(args)) s *= cells[CAR(args)].a;
      return alloc(T_NUM, s, 0, 0);
    }
    case 8: {
      long s = cells[a1].a;
      if (CDR(args) == NIL)
        s = -s;
      for (args = CDR(args); args != NIL; args = CDR(args))
        s -= cells[CAR(args)].a;
      return alloc(T_NUM, s, 0, 0);
    }
    case 9: return alloc(T_NUM, cells[a1].a / cells[a2].a, 0, 0);
    case 10: return alloc(T_NUM, cells[a1].a % cells[a2].a, 0, 0);
    case 11: return cells[a1].a < cells[a2].a ? sym_t_cell : NIL;
    case 12: return cells[a1].a > cells[a2].a ? sym_t_cell : NIL;
    case 13: return cells[a1].a == cells[a2].a ? sym_t_cell : NIL;
    case 14: return a1 == a2 ? sym_t_cell : NIL;
    default: return NIL;
    }
  }
  if (cells[fn].t == T_CLOS) {
    long frame = NIL, last = NIL, p = cells[fn].a, v = args;
    for (; p != NIL && v != NIL; p = CDR(p), v = CDR(v)) {
      long node = cons(cons(CAR(p), CAR(v)), NIL);
      if (frame == NIL)
        frame = node;
      else
        CDR(last) = node;
      last = node;
    }
    for (; p != NIL; p = CDR(p)) {
      long node = cons(cons(CAR(p), NIL), NIL);
      if (frame == NIL)
        frame = node;
      else
        CDR(last) = node;
      last = node;
    }
    if (last != NIL)
      CDR(last) = cells[fn].c;
    else
      frame = cells[fn].c;
    return eval_expr(cells[fn].b, frame);
  }
  printf("not a function\n");
  exit(1);
}

static long eval_expr(long e, long env) {
  long head;
  if (cells[e].t == T_NUM)
    return e;
  if (cells[e].t == T_SYM) {
    if (cells[e].a == sym_t)
      return e;
    if (cells[e].a == sym_nil)
      return NIL;
    return env_lookup(env, cells[e].a);
  }
  if (cells[e].t != T_PAIR)
    return e;
  head = CAR(e);
  if (cells[head].t == T_SYM) {
    long op = cells[head].a;
    if (op == sym_quote)
      return CAR(CDR(e));
    if (op == sym_if) {
      long c = eval_expr(CAR(CDR(e)), env);
      if (c != NIL)
        return eval_expr(CAR(CDR(CDR(e))), env);
      return CDR(CDR(CDR(e))) != NIL ? eval_expr(CAR(CDR(CDR(CDR(e)))), env)
                                     : NIL;
    }
    if (op == sym_define) {
      long target = CAR(CDR(e));
      long val;
      if (cells[target].t == T_PAIR) {
        val = alloc(T_CLOS, CDR(target), CAR(CDR(CDR(e))), env);
        global_env = cons(cons(CAR(target), val), global_env);
        return CAR(target);
      } else {
        val = eval_expr(CAR(CDR(CDR(e))), env);
        global_env = cons(cons(target, val), global_env);
        return target;
      }
    }
    if (op == sym_lambda)
      return alloc(T_CLOS, CAR(CDR(e)), CAR(CDR(CDR(e))), env);
    if (op == sym_let) {
      long binds = CAR(CDR(e)), frame = NIL, b, end;
      for (b = binds; b != NIL; b = CDR(b)) {
        long pair = cons(CAR(CAR(b)), NIL);
        CDR(pair) = eval_expr(CAR(CDR(CAR(b))), env);
        frame = cons(pair, frame);
      }
      if (frame == NIL)
        return eval_body(CDR(CDR(e)), env);
      end = frame;
      while (CDR(end) != NIL)
        end = CDR(end);
      CDR(end) = env;
      return eval_body(CDR(CDR(e)), frame);
    }
  }
  {
    long fn = eval_expr(head, env);
    long args = NIL, tail = NIL, a;
    for (a = CDR(e); a != NIL; a = CDR(a)) {
      long v = eval_expr(CAR(a), env);
      long node = cons(v, NIL);
      if (args == NIL)
        args = node;
      else
        CDR(tail) = node;
      tail = node;
    }
    return apply(fn, args);
  }
}

/* ---------------- test harness ---------------- */

static long subr(int id) {
  return alloc(T_SUBR, id, 0, 0);
}

static void interp_init(void) {
  sym_quote = intern("quote");
  sym_if = intern("if");
  sym_define = intern("define");
  sym_lambda = intern("lambda");
  sym_let = intern("let");
  sym_nil = intern("nil");
  sym_t = intern("t");
  sym_t_cell = alloc(T_SYM, sym_t, 0, 0);
  global_env = NIL;
  global_env = cons(cons(alloc(T_SYM, intern("cons"), 0, 0), subr(0)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("car"), 0, 0), subr(1)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("cdr"), 0, 0), subr(2)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("atom"), 0, 0), subr(3)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("null"), 0, 0), subr(4)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("pair"), 0, 0), subr(5)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("+"), 0, 0), subr(6)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("*"), 0, 0), subr(7)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("-"), 0, 0), subr(8)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("/"), 0, 0), subr(9)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("mod"), 0, 0), subr(10)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("<"), 0, 0), subr(11)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern(">"), 0, 0), subr(12)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("="), 0, 0), subr(13)), global_env);
  global_env = cons(cons(alloc(T_SYM, intern("eq"), 0, 0), subr(14)), global_env);
}

static int failures;

static void run_case(const char *name, const char *src, const char *want) {
  char out[512];
  int n = 0;
  long v = NIL;
  rd = src;
  for (;;) {
    skip_ws();
    if (*rd == 0)
      break;
    v = eval_expr(parse_expr(), global_env);
  }
  pcell(v, out, &n);
  out[n] = 0;
  if (strcmp(out, want) != 0) {
    printf("%-12s FAIL: got \"%s\", want \"%s\"\n", name, out, want);
    failures++;
  } else {
    printf("%-12s ok  %s\n", name, out);
  }
}

int main(void) {
  interp_init();
  run_case("arith", "(+ 1 2 3)", "6");
  run_case("nested", "(* 2 (+ 3 4) (- 10 8))", "28");
  run_case("div-mod", "(cons (/ 17 5) (mod 17 5))", "(3 . 2)");
  run_case("neg", "(- 0 7)", "-7");
  run_case("cmp", "(cons (< 2 3) (cons (< 3 3) (> 3 2)))", "(t nil . t)");
  run_case("quote", "'(a b c)", "(a b c)");
  run_case("list-ops", "(cons (car '(1 2 3)) (cdr '(1 2 3)))", "(1 2 3)");
  run_case("preds", "(cons (null nil) (cons (atom 3) (pair '(1))))", "(t t . t)");
  run_case("if", "(if (< 1 2) 42 43)", "42");
  run_case("fact",
           "(define (fact n) (if (< n 2) 1 (* n (fact (- n 1))))) (fact 10)",
           "3628800");
  run_case("fib",
           "(define (fib n) (if (< n 2) n (+ (fib (- n 1)) (fib (- n 2))))) (fib 15)",
           "610");
  run_case("map",
           "(define (map f l) (if (null l) nil (cons (f (car l)) (map f (cdr l)))))"
           " (map (lambda (x) (* x x)) '(1 2 3 4 5))",
           "(1 4 9 16 25)");
  run_case("reverse",
           "(define (rev l acc) (if (null l) acc (rev (cdr l) (cons (car l) acc))))"
           " (rev '(1 2 3 4 5) nil)",
           "(5 4 3 2 1)");
  run_case("length",
           "(define (len l) (if (null l) 0 (+ 1 (len (cdr l))))) (len '(a b c d e f))",
           "6");
  run_case("merge",
           "(define (merge a b)"
           " (if (null a) b"
           " (if (null b) a"
           " (if (< (car a) (car b))"
           " (cons (car a) (merge (cdr a) b))"
           " (cons (car b) (merge a (cdr b)))))))"
           " (merge '(2 5 9) '(1 3 7))",
           "(1 2 3 5 7 9)");
  run_case("let", "(let ((a 2) (b 3)) (+ (* a a) (* b b)))", "13");
  run_case("shadow", "(define x 10) (define (f x) (+ x 1)) (cons (f 5) x)",
           "(6 . 10)");
  run_case("closure",
           "(define (adder n) (lambda (x) (+ x n)))"
           " (cons ((adder 3) 4) ((adder 10) 4))",
           "(7 . 14)");
  run_case("primes",
           "(define (prime n d) (if (> (* d d) n) 1 (if (= (mod n d) 0) 0 (prime n (+ d 1)))))"
           " (define (sum-primes i acc)"
           " (if (> i 29) acc (sum-primes (+ i 1) (+ acc (* (prime i 2) i)))))"
           " (sum-primes 2 0)",
           "129");
  run_case("sum-to",
           "(define (sum-to n) (if (= n 0) 0 (+ n (sum-to (- n 1))))) (sum-to 1000)",
           "500500");
  run_case("iota-sum",
           "(define (iota a b) (if (> a b) nil (cons a (iota (+ a 1) b))))"
           " (define (sum l) (if (null l) 0 (+ (car l) (sum (cdr l)))))"
           " (sum (iota 1 100))",
           "5050");
  printf("lisp: %d failures\n", failures);
  return failures == 0 ? 0 : 1;
}
