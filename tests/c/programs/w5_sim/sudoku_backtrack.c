// FEATURES: lang.prog.numeric lang.prog.data-structures lang.expr.arith lang.expr.logical
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.stmt.return
// FEATURES: lang.decl.array-declarator lang.init.array lang.init.string-array lang.expr.subscript
// FEATURES: lang.expr.bitwise lang.func.recursion lang.func.definition lang.decl.struct
// FEATURES: lang.func.struct-arg lang.expr.compound-assign lang.stmt.break-continue
// EXIT: 0
// ORACLE: any
/* Sudoku solver by backtracking with candidate bitmasks and a
 * minimum-remaining-values heuristic.  Solves three puzzles of
 * increasing difficulty, re-checks every solution with an independent
 * row/column/box permutation test, and prints the grids. */
#include <stdio.h>

typedef struct {
  char givens[9][10];
} Puzzle;

static const Puzzle puzzles[3] = {{
                                     "53..7....",
                                     "6..195...",
                                     ".98....6.",
                                     "8...6...3",
                                     "4..8.3..1",
                                     "7...2...6",
                                     ".6....28.",
                                     "...419..5",
                                     "....8..79",
                                 },
                                 {
                                     "5..6..9..",
                                     "6..1..3..",
                                     "1..3..5..",
                                     "8..7..4..",
                                     "4..8..7..",
                                     "7..9..8..",
                                     "9..5..2..",
                                     "2..4..6..",
                                     "3..2..1..",
                                 },
                                 {
                                     "5.......2",
                                     ".7...5...",
                                     "1.8......",
                                     "...7...2.",
                                     "4...5....",
                                     ".....4...",
                                     "......2.4",
                                     "...4...3.",
                                     "3.......9",
                                 }};

static int grid[9][9];
static int rowmask[9], colmask[9], boxmask[9];

static int box_of(int r, int c) { return (r / 3) * 3 + c / 3; }

static int popcount9(int m) {
  int n = 0;
  while (m) {
    m &= m - 1;
    n++;
  }
  return n;
}

static int bit_index(int b) {
  int i = 0;
  while ((b >> i) != 1) i++;
  return i;
}

/* recursive solver: picks the empty cell with the fewest candidates */
static int solve_rec(void) {
  int best_r = -1, best_c = -1, best_count = 10, best_mask = 0;
  for (int r = 0; r < 9; r++) {
    for (int c = 0; c < 9; c++) {
      if (grid[r][c] != 0) continue;
      int used = rowmask[r] | colmask[c] | boxmask[box_of(r, c)];
      int cand = ~used & 0x3FE; /* digits 1..9 */
      if (cand == 0) return 0;
      int cnt = popcount9(cand);
      if (cnt < best_count) {
        best_count = cnt;
        best_r = r;
        best_c = c;
        best_mask = cand;
      }
    }
  }
  if (best_r < 0) return 1; /* no empty cell: solved */
  int mask = best_mask;
  while (mask) {
    int b = mask & (-mask);
    mask ^= b;
    int d = bit_index(b);
    grid[best_r][best_c] = d;
    rowmask[best_r] |= b;
    colmask[best_c] |= b;
    boxmask[box_of(best_r, best_c)] |= b;
    if (solve_rec()) return 1;
    grid[best_r][best_c] = 0;
    rowmask[best_r] &= ~b;
    colmask[best_c] &= ~b;
    boxmask[box_of(best_r, best_c)] &= ~b;
  }
  return 0;
}

static int check(const int g[9][9], const Puzzle *p) {
  for (int i = 0; i < 9; i++) {
    int seen_r = 0, seen_c = 0, seen_b = 0;
    for (int j = 0; j < 9; j++) {
      int v;
      v = g[i][j];
      if (v < 1 || v > 9 || (seen_r & (1 << v))) return 0;
      seen_r |= 1 << v;
      v = g[j][i];
      if (v < 1 || v > 9 || (seen_c & (1 << v))) return 0;
      seen_c |= 1 << v;
      v = g[(i / 3) * 3 + j / 3][(i % 3) * 3 + j % 3];
      if (v < 1 || v > 9 || (seen_b & (1 << v))) return 0;
      seen_b |= 1 << v;
    }
  }
  for (int r = 0; r < 9; r++)
    for (int c = 0; c < 9; c++)
      if (p->givens[r][c] != '.') {
        int want = p->givens[r][c] - '0';
        if (g[r][c] != want) return 0;
      }
  return 1;
}

int main(void) {
  for (int pi = 0; pi < 3; pi++) {
    const Puzzle *p = &puzzles[pi];
    for (int i = 0; i < 9; i++) {
      rowmask[i] = 0;
      colmask[i] = 0;
      boxmask[i] = 0;
    }
    int givens = 0;
    for (int r = 0; r < 9; r++) {
      for (int c = 0; c < 9; c++) {
        char ch = p->givens[r][c];
        if (ch == '.') {
          grid[r][c] = 0;
        } else {
          int d = ch - '0';
          grid[r][c] = d;
          int b = 1 << d;
          if ((rowmask[r] | colmask[c] | boxmask[box_of(r, c)]) & b) {
            printf("puzzle %d: invalid givens\n", pi);
            return 1;
          }
          rowmask[r] |= b;
          colmask[c] |= b;
          boxmask[box_of(r, c)] |= b;
          givens++;
        }
      }
    }
    printf("puzzle %d: givens=%d\n", pi, givens);
    if (!solve_rec()) {
      printf("puzzle %d: no solution\n", pi);
      return 1;
    }
    for (int r = 0; r < 9; r++) {
      for (int c = 0; c < 9; c++) putchar('0' + grid[r][c]);
      putchar('\n');
    }
    printf("valid=%d\n", check(grid, p));
  }
  return 0;
}
