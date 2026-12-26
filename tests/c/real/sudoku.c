// FEATURES: lang.prog.numeric lang.prog.data-structures lang.expr.bitwise lang.func.recursion lang.decl.struct lang.init.array
// TIMEOUT: 30
// A Sudoku solver: plain backtracking over the empty cells with row/column/
// box bitmasks for candidate pruning.  The program solves a classic easy
// puzzle and Arto Inkala's "world's hardest" puzzle, checks every solution
// against a reference grid computed with an independent solver, re-validates
// each solution from scratch (all rows, columns and boxes are permutations
// of 1..9 and every given clue is preserved), and counts the solutions of a
// low-clue puzzle up to a fixed cap to prove it is not unique.  Exit status
// is 0 only when every check passes.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define ALL_MASK 0x3feu /* bits 1..9 set */

typedef struct {
  int grid[81];
  unsigned row[9], col[9], box[9];
  int empties[81];
  int nempty;
  long steps;
} sudoku;

static int box_of(int i, int j) {
  return (i / 3) * 3 + j / 3;
}

static void su_init(sudoku *s, const char *p) {
  int i, j;
  memset(s, 0, sizeof *s);
  for (i = 0; i < 9; i++) {
    for (j = 0; j < 9; j++) {
      int v = p[i * 9 + j] - '0';
      s->grid[i * 9 + j] = v;
      if (v == 0) {
        s->empties[s->nempty++] = i * 9 + j;
      } else {
        s->row[i] |= 1u << v;
        s->col[j] |= 1u << v;
        s->box[box_of(i, j)] |= 1u << v;
      }
    }
  }
}

/* depth-first backtracking over the empty cells in order */
static int su_solve(sudoku *s, int k) {
  int cell, i, j, b, v;
  unsigned cand;
  if (k == s->nempty)
    return 1;
  cell = s->empties[k];
  i = cell / 9;
  j = cell % 9;
  b = box_of(i, j);
  cand = ALL_MASK & ~(s->row[i] | s->col[j] | s->box[b]);
  for (v = 1; v <= 9; v++) {
    if ((cand >> v) & 1u) {
      s->grid[cell] = v;
      s->row[i] |= 1u << v;
      s->col[j] |= 1u << v;
      s->box[b] |= 1u << v;
      s->steps++;
      if (su_solve(s, k + 1))
        return 1;
      s->grid[cell] = 0;
      s->row[i] &= ~(1u << v);
      s->col[j] &= ~(1u << v);
      s->box[b] &= ~(1u << v);
    }
  }
  return 0;
}

/* count solutions, stopping once the cap is reached */
static long su_count(sudoku *s, int k, long cap) {
  int cell, i, j, b, v;
  unsigned cand;
  long total = 0;
  if (k == s->nempty)
    return 1;
  cell = s->empties[k];
  i = cell / 9;
  j = cell % 9;
  b = box_of(i, j);
  cand = ALL_MASK & ~(s->row[i] | s->col[j] | s->box[b]);
  for (v = 1; v <= 9 && total < cap; v++) {
    if ((cand >> v) & 1u) {
      s->grid[cell] = v;
      s->row[i] |= 1u << v;
      s->col[j] |= 1u << v;
      s->box[b] |= 1u << v;
      s->steps++;
      total += su_count(s, k + 1, cap - total);
      s->grid[cell] = 0;
      s->row[i] &= ~(1u << v);
      s->col[j] &= ~(1u << v);
      s->box[b] &= ~(1u << v);
    }
  }
  return total;
}

/* full independent re-validation of a completed grid */
static int su_valid_complete(const int *g) {
  int i, j, bi, bj;
  for (i = 0; i < 9; i++) {
    unsigned m = 0;
    for (j = 0; j < 9; j++)
      m |= 1u << g[i * 9 + j];
    if (m != ALL_MASK)
      return 0;
  }
  for (j = 0; j < 9; j++) {
    unsigned m = 0;
    for (i = 0; i < 9; i++)
      m |= 1u << g[i * 9 + j];
    if (m != ALL_MASK)
      return 0;
  }
  for (bi = 0; bi < 3; bi++) {
    for (bj = 0; bj < 3; bj++) {
      unsigned m = 0;
      for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
          m |= 1u << g[(bi * 3 + i) * 9 + bj * 3 + j];
      if (m != ALL_MASK)
        return 0;
    }
  }
  return 1;
}

/* every given clue must survive unchanged in the solution */
static int su_preserves_clues(const int *g, const char *p) {
  int i;
  for (i = 0; i < 81; i++)
    if (p[i] != '0' && g[i] != p[i] - '0')
      return 0;
  return 1;
}

static int failures;

static void print_grid(const int *g) {
  int i;
  for (i = 0; i < 9; i++) {
    int j;
    for (j = 0; j < 9; j++)
      putchar('0' + g[i * 9 + j]);
    putchar('\n');
  }
}

static void solve_case(const char *name, const char *puzzle,
                       const char *reference) {
  sudoku s;
  char got[10];
  int i, ok;
  su_init(&s, puzzle);
  if (!su_solve(&s, 0)) {
    printf("%s: NO SOLUTION FOUND\n", name);
    failures++;
    return;
  }
  for (i = 0; i < 9; i++) {
    int j;
    for (j = 0; j < 9; j++)
      got[j] = (char)('0' + s.grid[i * 9 + j]);
    got[9] = 0;
    if (strncmp(got, reference + i * 10, 9) != 0)
      break;
  }
  ok = i == 9;
  if (!su_valid_complete(s.grid)) {
    printf("%s: solution fails independent validation\n", name);
    failures++;
    return;
  }
  if (!su_preserves_clues(s.grid, puzzle)) {
    printf("%s: solution clobbers a clue\n", name);
    failures++;
    return;
  }
  printf("%s: solved in %ld steps, %s reference grid\n", name, s.steps,
         ok ? "matches" : "DOES NOT MATCH");
  print_grid(s.grid);
  if (!ok)
    failures++;
}

int main(void) {
  static const char easy[] =
    "530070000"
    "600195000"
    "098000060"
    "800060003"
    "400803001"
    "700020006"
    "060000280"
    "000419005"
    "000080079";
  static const char easy_ref[] =
    "534678912\n"
    "672195348\n"
    "198342567\n"
    "859761423\n"
    "426853791\n"
    "713924856\n"
    "961537284\n"
    "287419635\n"
    "345286179\n";
  static const char hard[] =
    "800000000"
    "003600000"
    "000030000"
    "000700000"
    "000003400"
    "000050000"
    "600000000"
    "000000200"
    "700000000";
  static const char hard_ref[] =
    "812475369\n"
    "453619728\n"
    "967238145\n"
    "134782596\n"
    "578963412\n"
    "296154837\n"
    "621547983\n"
    "345896271\n"
    "789321654\n";
  static const char fewclues[] =
    "100000089"
    "000009002"
    "000000450"
    "007600000"
    "003900000"
    "050001000"
    "000400000"
    "900000000"
    "082000000";
  static const char antibrute[] =
    "000000000"
    "000003085"
    "001020000"
    "000507000"
    "004000100"
    "090000000"
    "500000073"
    "002010000"
    "000040009";
  static const char antibrute_ref[] =
    "987654321\n"
    "246173985\n"
    "351928746\n"
    "128537694\n"
    "634892157\n"
    "795461832\n"
    "519286473\n"
    "472319568\n"
    "863745219\n";

  printf("== easy puzzle ==\n");
  solve_case("easy", easy, easy_ref);

  printf("== hard puzzle (Inkala) ==\n");
  solve_case("hard", hard, hard_ref);

  printf("== anti-brute-force puzzle ==\n");
  solve_case("antibrute", antibrute, antibrute_ref);

  printf("== low-clue puzzle: solution count (cap 100) ==\n");
  {
    sudoku s;
    long count;
    su_init(&s, fewclues);
    count = su_count(&s, 0, 100);
    printf("solutions found: %ld%s\n", count, count >= 100 ? " (hit cap)" : "");
    if (count < 3) {
      printf("expected multiple solutions, got %ld\n", count);
      failures++;
    } else {
      printf("multiple-solution check ok\n");
    }
  }

  printf("== determinism: re-solving the easy puzzle ==\n");
  {
    sudoku a, b;
    int i, same = 1;
    long steps_a, steps_b;
    su_init(&a, easy);
    su_init(&b, easy);
    su_solve(&a, 0);
    su_solve(&b, 0);
    steps_a = a.steps;
    steps_b = b.steps;
    for (i = 0; i < 81; i++)
      if (a.grid[i] != b.grid[i])
        same = 0;
    if (same && steps_a == steps_b) {
      printf("determinism check ok (%ld steps both runs)\n", steps_a);
    } else {
      printf("determinism check FAILED (steps %ld vs %ld)\n", steps_a, steps_b);
      failures++;
    }
  }

  printf("== summary: %s (%d failures) ==\n",
         failures == 0 ? "all ok" : "FAILED", failures);
  return failures == 0 ? 0 : 1;
}
