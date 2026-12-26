// FEATURES: lang.prog.numeric lang.func.recursion lang.expr.arith lang.expr.bitwise
// FEATURES: lang.expr.relational lang.expr.logical lang.stmt.for lang.stmt.if
// FEATURES: lang.stmt.return lang.decl.array-declarator lang.expr.subscript
// EXIT: 0
// ORACLE: any
/* N-queens by backtracking with column/diagonal bitmasks.  Counts all
 * solutions for N=1..8 (1, 0, 0, 2, 10, 4, 40, 92) and prints the first
 * solution for N=8 in lexicographic order as a board. */
#include <stdio.h>

static int sol_count;
static int first_sol[8];
static int found_first;

static void solve(int n, int row, unsigned int cols, unsigned int d1, unsigned int d2, int *rows) {
  if (row == n) {
    if (!found_first) {
      for (int i = 0; i < n; i++) first_sol[i] = rows[i];
      found_first = 1;
    }
    sol_count++;
    return;
  }
  unsigned int full = (1u << n) - 1u;
  unsigned int free_ = full & ~(cols | d1 | d2);
  while (free_ != 0) {
    unsigned int bit = free_ & (~free_ + 1u); /* lowest set bit */
    free_ ^= bit;
    int col = 0;
    while ((bit >> col) != 1u) col++;
    rows[row] = col;
    solve(n, row + 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1, rows);
  }
}

static int count_queens(int n) {
  int rows[8];
  sol_count = 0;
  found_first = 0;
  solve(n, 0, 0u, 0u, 0u, rows);
  return sol_count;
}

int main(void) {
  int expected[] = {1, 0, 0, 2, 10, 4, 40, 92};
  int ok = 1;
  for (int n = 1; n <= 8; n++) {
    int c = count_queens(n);
    if (c != expected[n - 1]) ok = 0;
    printf("N=%d solutions=%d\n", n, c);
  }
  /* verify the first N=8 solution really is a solution */
  int valid = 1;
  for (int r = 0; r < 8; r++)
    for (int s = r + 1; s < 8; s++) {
      int dc = first_sol[r] - first_sol[s];
      if (dc < 0) dc = -dc;
      if (dc == 0 || dc == s - r) valid = 0;
    }
  for (int r = 0; r < 8; r++) {
    for (int c = 0; c < 8; c++) putchar(first_sol[r] == c ? 'Q' : '.');
    putchar('\n');
  }
  printf("first_valid=%d all_ok=%d\n", valid, ok);
  return valid && ok ? 0 : 1;
}
