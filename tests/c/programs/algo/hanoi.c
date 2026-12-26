// FEATURES: lang.prog.numeric lang.func.recursion lang.expr.arith lang.expr.incdec
// FEATURES: lang.stmt.if lang.stmt.for lang.decl.array-declarator lang.expr.subscript
// FEATURES: lang.expr.compound-assign lang.stmt.compound-scope lang.expr.sizeof
// EXIT: 0
// ORACLE: any
/* Tower of Hanoi: prints the full 31-move solution for n=5, verifies each
 * move is legal by simulating the pegs, and counts moves for n=16 (65535)
 * without printing them. */
#include <stdio.h>

static int pegs[3][16];
static int heights[3];
static int moves;
static int legal;
static int print_moves;

static void move_disk(int from, int to) {
  if (heights[from] == 0) {
    legal = 0;
    return;
  }
  int d = pegs[from][heights[from] - 1];
  heights[from]--;
  if (heights[to] > 0 && pegs[to][heights[to] - 1] < d) legal = 0;
  pegs[to][heights[to]] = d;
  heights[to]++;
  moves++;
  if (print_moves) printf("move %d: %d -> %d\n", moves, from, to);
}

static void hanoi(int n, int from, int to, int via) {
  if (n == 0) return;
  hanoi(n - 1, from, via, to);
  move_disk(from, to);
  hanoi(n - 1, via, to, from);
}

int main(void) {
  int n = 5;
  for (int i = 0; i < n; i++) {
    pegs[0][i] = n - i;
  }
  heights[0] = n;
  heights[1] = 0;
  heights[2] = 0;
  moves = 0;
  legal = 1;
  print_moves = 1;
  hanoi(n, 0, 2, 1);
  print_moves = 0;
  printf("moves=%d legal=%d done=%d\n", moves, legal, heights[2] == n);
  printf("top=%d bottom=%d\n", pegs[2][0], pegs[2][n - 1]);

  /* count-only run for n=16 */
  for (int i = 0; i < 16; i++) pegs[0][i] = 16 - i;
  heights[0] = 16;
  heights[1] = 0;
  heights[2] = 0;
  moves = 0;
  legal = 1;
  hanoi(16, 0, 2, 1);
  printf("n=16 moves=%d legal=%d\n", moves, legal);
  return legal && moves == 65535 && heights[2] == 16 ? 0 : 1;
}
