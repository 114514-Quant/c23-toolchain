// FEATURES: lang.func.recursion lang.func.definition lang.expr.arith lang.expr.relational
// FEATURES: lang.expr.logical lang.stmt.for lang.stmt.if lang.stmt.while lang.stmt.return
// FEATURES: lang.decl.array-declarator lang.init.array lang.expr.subscript lang.func.struct-arg
// FEATURES: lang.decl.struct lang.init.struct lang.expr.compound-assign
// EXIT: 0
// ORACLE: any
/* N-queens with symmetry reduction.
 * Uses an explicit column array with an O(1) diagonal test (no bit
 * tricks), counts all solutions for N=4..9, reduces the N=6 solutions
 * to equivalence classes under the eight board symmetries (rotations
 * and reflections), and prints one canonical representative board per
 * class. */
#include <stdio.h>
#include <stdlib.h>

#define MAXN 9

typedef struct {
  int n;
  int q[MAXN]; /* q[row] = column */
} Board;

static long total_count;
static Board classes[32];
static int nclasses;

static int safe(const Board *b, int row, int col) {
  for (int r = 0; r < row; r++) {
    int c = b->q[r];
    if (c == col) return 0;
    if (abs(r - row) == abs(c - col)) return 0;
  }
  return 1;
}

static void solve(const Board *b, int row) {
  if (row == b->n) {
    total_count++;
    return;
  }
  for (int col = 0; col < b->n; col++) {
    if (safe(b, row, col)) {
      Board next = *b;
      next.q[row] = col;
      solve(&next, row + 1);
    }
  }
}

/* 90-degree clockwise rotation: queen at (r, c) moves to (c, n-1-r) */
static void rotate(const Board *b, Board *out) {
  out->n = b->n;
  for (int r = 0; r < b->n; r++) out->q[b->q[r]] = b->n - 1 - r;
}

static void mirror(const Board *b, Board *out) {
  out->n = b->n;
  for (int r = 0; r < b->n; r++) out->q[r] = b->n - 1 - b->q[r];
}

static int same_board(const Board *a, const Board *b) {
  if (a->n != b->n) return 0;
  for (int i = 0; i < a->n; i++)
    if (a->q[i] != b->q[i]) return 0;
  return 1;
}

static int board_less(const Board *a, const Board *b) {
  for (int i = 0; i < a->n; i++) {
    if (a->q[i] != b->q[i]) return a->q[i] < b->q[i];
  }
  return 0;
}

/* canonical form: lexicographically smallest of the 8 symmetric images */
static void canonical(Board *b) {
  Board best = *b;
  Board m;
  mirror(b, &m);
  Board sources[2];
  sources[0] = *b;
  sources[1] = m;
  for (int s = 0; s < 2; s++) {
    for (int k = 0; k < 4; k++) {
      if (board_less(&sources[s], &best)) best = sources[s];
      Board r;
      rotate(&sources[s], &r);
      sources[s] = r;
    }
  }
  *b = best;
}

static int class_seen(const Board *b) {
  for (int i = 0; i < nclasses; i++)
    if (same_board(&classes[i], b)) return 1;
  return 0;
}

/* recursive enumeration that also collects canonical N=6 representatives */
static void collect(Board *b, int row) {
  if (row == b->n) {
    total_count++;
    if (b->n == 6) {
      Board sol = *b;
      canonical(&sol);
      if (!class_seen(&sol) && nclasses < 32) classes[nclasses++] = sol;
    }
    return;
  }
  for (int col = 0; col < b->n; col++) {
    if (!safe(b, row, col)) continue;
    Board next = *b;
    next.q[row] = col;
    collect(&next, row + 1);
  }
}

int main(void) {
  long expect[6] = {2, 10, 4, 40, 92, 352};
  for (int n = 4; n <= 9; n++) {
    Board b;
    b.n = n;
    total_count = 0;
    solve(&b, 0);
    printf("N=%d solutions=%ld expected=%ld match=%d\n", n, total_count, expect[n - 4],
           total_count == expect[n - 4]);
  }

  Board b;
  b.n = 6;
  for (int i = 0; i < 6; i++) b.q[i] = 0;
  nclasses = 0;
  total_count = 0;
  collect(&b, 0);
  printf("N=6 solutions=%ld classes=%d\n", total_count, nclasses);
  for (int c = 0; c < nclasses; c++) {
    printf("class %d:", c);
    for (int r = 0; r < 6; r++) printf(" %d", classes[c].q[r]);
    printf("\n");
    for (int r = 0; r < 6; r++) {
      for (int col = 0; col < 6; col++) putchar(col == classes[c].q[r] ? 'Q' : '.');
      putchar('\n');
    }
  }
  return 0;
}
