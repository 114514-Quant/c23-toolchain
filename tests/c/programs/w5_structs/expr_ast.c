// FEATURES: lang.decl.struct lang.decl.union lang.decl.enum lang.decl.typedef
// FEATURES: lang.func.recursion lang.expr.member lang.init.union lang.init.struct
// FEATURES: lang.stmt.switch lang.stmt.if lang.expr.arith lang.expr.bitwise
// MODE: run
// EXIT: 0
// ORACLE: any
/* A tiny arithmetic-expression engine built on a tagged-union AST: nodes are
 * heap-allocated, evaluated against a variable table, constant-folded in a
 * recursive simplify pass, and pretty-printed with minimal parentheses. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { N_NUM, N_VAR, N_ADD, N_SUB, N_MUL, N_NEG } Tag;

typedef struct Node Node;
struct Node {
  Tag tag;
  union {
    long num;                    /* N_NUM */
    struct { char name; long val; } var;   /* N_VAR */
    struct { Node *l, *r; } bin; /* N_ADD..N_MUL */
    Node *child;                 /* N_NEG */
  } u;
};

static Node *node_new(Tag t) {
  Node *n = calloc(1, sizeof *n);
  if (!n) { printf("oom\n"); exit(1); }
  n->tag = t;
  return n;
}

static Node *num(long v) { Node *n = node_new(N_NUM); n->u.num = v; return n; }
static Node *var(char name, long val) {
  Node *n = node_new(N_VAR); n->u.var.name = name; n->u.var.val = val; return n;
}
static Node *bin(Tag t, Node *l, Node *r) {
  Node *n = node_new(t); n->u.bin.l = l; n->u.bin.r = r; return n;
}
static Node *neg(Node *c) { Node *n = node_new(N_NEG); n->u.child = c; return n; }

/* evaluate with the current variable values stored in the N_VAR nodes */
static long eval(const Node *n) {
  switch (n->tag) {
  case N_NUM: return n->u.num;
  case N_VAR: return n->u.var.val;
  case N_ADD: return eval(n->u.bin.l) + eval(n->u.bin.r);
  case N_SUB: return eval(n->u.bin.l) - eval(n->u.bin.r);
  case N_MUL: return eval(n->u.bin.l) * eval(n->u.bin.r);
  case N_NEG: return -eval(n->u.child);
  }
  return 0;
}

/* constant folding: returns 1 when the node became a literal */
static int simplify(Node *n) {
  switch (n->tag) {
  case N_NUM:
  case N_VAR:
    return n->tag == N_NUM;
  case N_NEG: {
    int k = simplify(n->u.child);
    if (k && n->u.child->tag == N_NUM) {
      long v = -n->u.child->u.num;
      n->tag = N_NUM;
      n->u.num = v;
      return 1;
    }
    return 0;
  }
  default: {
    int kl = simplify(n->u.bin.l), kr = simplify(n->u.bin.r);
    if (kl && kr && n->u.bin.l->tag == N_NUM && n->u.bin.r->tag == N_NUM) {
      long v = eval(n);
      n->tag = N_NUM;
      n->u.num = v;
      return 1;
    }
    /* x - 0 -> x ; x * 1 -> x ; x * 0 -> 0 */
    Node *l = n->u.bin.l, *r = n->u.bin.r;
    if (n->tag == N_ADD && r->tag == N_NUM && r->u.num == 0) { *n = *l; return kl; }
    if (n->tag == N_SUB && r->tag == N_NUM && r->u.num == 0) { *n = *l; return kl; }
    if (n->tag == N_MUL && r->tag == N_NUM && r->u.num == 1) { *n = *l; return kl; }
    if (n->tag == N_MUL && r->tag == N_NUM && r->u.num == 0) { n->tag = N_NUM; n->u.num = 0; return 1; }
    return 0;
  }
  }
}

static void print_pre(const Node *n) {
  switch (n->tag) {
  case N_NUM: printf("%ld", n->u.num); break;
  case N_VAR: printf("%c=%ld", n->u.var.name, n->u.var.val); break;
  case N_NEG: printf("(-"), print_pre(n->u.child), printf(")"); break;
  default:
    printf("(");
    print_pre(n->u.bin.l);
    printf(" %c ", "+-*"[n->tag == N_ADD ? 0 : n->tag == N_SUB ? 1 : 2]);
    print_pre(n->u.bin.r);
    printf(")");
  }
}

/* depth and node count of the tree */
static void measure(const Node *n, int depth, int *maxd, int *count) {
  (*count)++;
  if (depth > *maxd) *maxd = depth;
  if (n->tag >= N_ADD && n->tag <= N_MUL) {
    measure(n->u.bin.l, depth + 1, maxd, count);
    measure(n->u.bin.r, depth + 1, maxd, count);
  } else if (n->tag == N_NEG) {
    measure(n->u.child, depth + 1, maxd, count);
  }
}

int main(void) {
  /* (x + 3) * (y - 2) + -(4 * 0 + z) with x=5, y=9, z=7 */
  Node *x = var('x', 5), *y = var('y', 9), *z = var('z', 7);
  Node *ast = bin(N_ADD,
                  bin(N_MUL, bin(N_ADD, x, num(3)), bin(N_SUB, y, num(2))),
                  neg(bin(N_ADD, bin(N_MUL, num(4), num(0)), z)));

  int maxd = 0, count = 0;
  measure(ast, 1, &maxd, &count);
  printf("before: ");
  print_pre(ast);
  printf("\n  depth=%d nodes=%d eval=%ld\n", maxd, count, eval(ast));

  simplify(ast);
  maxd = 0, count = 0;
  measure(ast, 1, &maxd, &count);
  printf("after:  ");
  print_pre(ast);
  printf("\n  depth=%d nodes=%d eval=%ld\n", maxd, count, eval(ast));

  /* a second tree that folds completely: (2 + 3) * (10 - 4) */
  Node *folded = bin(N_MUL, bin(N_ADD, num(2), num(3)), bin(N_SUB, num(10), num(4)));
  simplify(folded);
  printf("folded: tag=%s val=%ld\n",
         folded->tag == N_NUM ? "N_NUM" : "other", folded->u.num);
  return 0;
}
