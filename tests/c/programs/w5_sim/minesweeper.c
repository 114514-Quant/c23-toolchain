// FEATURES: lang.prog.numeric lang.prog.data-structures lang.expr.arith lang.expr.relational
// FEATURES: lang.expr.logical lang.stmt.for lang.stmt.while lang.stmt.if lang.stmt.return
// FEATURES: lang.decl.array-declarator lang.init.array lang.decl.struct lang.init.struct
// FEATURES: lang.expr.subscript lang.expr.compound-assign lang.func.recursion
// EXIT: 0
// ORACLE: any
/* Minesweeper board with flood-fill reveals.
 * Ten mines are dropped on a 9x9 field by a fixed-seed xorshift32
 * generator (linear probing for collisions), hint numbers are counted,
 * and three clicks are resolved with recursive flood fill.  Prints the
 * final revealed board and statistics. */
#include <stdio.h>

#define N 9
#define MINES 10

static int mine[N][N];     /* 1 if mined */
static int revealed[N][N]; /* 1 if revealed */
static int hint[N][N];     /* neighbouring mine count */
static unsigned rng = 20261215u;

static unsigned xorshift32(void) {
  unsigned x = rng;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  rng = x;
  return x;
}

static void place_mines(void) {
  int placed = 0;
  while (placed < MINES) {
    unsigned r = xorshift32();
    int idx = (int)(r % (unsigned)(N * N));
    int y = idx / N, x = idx % N;
    if (mine[y][x]) continue;
    mine[y][x] = 1;
    placed++;
  }
}

static int inside(int y, int x) { return y >= 0 && y < N && x >= 0 && x < N; }

static void compute_hints(void) {
  for (int y = 0; y < N; y++) {
    for (int x = 0; x < N; x++) {
      int n = 0;
      for (int dy = -1; dy <= 1; dy++)
        for (int dx = -1; dx <= 1; dx++) {
          if (dy == 0 && dx == 0) continue;
          int yy = y + dy, xx = x + dx;
          if (inside(yy, xx)) n += mine[yy][xx];
        }
      hint[y][x] = n;
    }
  }
}

/* recursive flood fill: reveal this cell, and if it is a zero hint,
 * reveal all neighbours too */
static void reveal(int y, int x) {
  if (!inside(y, x) || revealed[y][x] || mine[y][x]) return;
  revealed[y][x] = 1;
  if (hint[y][x] != 0) return;
  for (int dy = -1; dy <= 1; dy++)
    for (int dx = -1; dx <= 1; dx++)
      if (dy != 0 || dx != 0) reveal(y + dy, x + dx);
}

int main(void) {
  static const int clicks[3][2] = {{0, 0}, {5, 3}, {8, 8}};
  place_mines();
  compute_hints();
  for (int c = 0; c < 3; c++) reveal(clicks[c][0], clicks[c][1]);

  int revealed_count = 0, hint_zero = 0;
  for (int y = 0; y < N; y++) {
    for (int x = 0; x < N; x++) {
      revealed_count += revealed[y][x];
      if (hint[y][x] == 0) hint_zero++;
    }
  }
  for (int y = 0; y < N; y++) {
    for (int x = 0; x < N; x++) {
      if (mine[y][x])
        putchar('*');
      else if (revealed[y][x])
        putchar('0' + hint[y][x]);
      else
        putchar('.');
    }
    putchar('\n');
  }
  printf("mines=%d revealed=%d zero_hints=%d\n", MINES, revealed_count, hint_zero);
  for (int y = 0; y < N; y++) {
    int rowr = 0;
    for (int x = 0; x < N; x++) rowr += revealed[y][x];
    printf("row%d=%d\n", y, rowr);
  }
  return 0;
}
