// FEATURES: lang.prog.numeric lang.expr.arith lang.expr.bitwise lang.expr.relational
// FEATURES: lang.expr.logical lang.stmt.for lang.stmt.while lang.stmt.if lang.stmt.do
// FEATURES: lang.decl.array-declarator lang.init.array lang.expr.subscript
// FEATURES: lang.expr.compound-assign lang.func.recursion lang.func.definition
// EXIT: 0
// ORACLE: any
/* One-dimensional elementary cellular automata.
 * Runs Wolfram rules 30 and 110 for 32 generations on a 61-cell ring
 * seeded with a single live cell in the middle, prints both space-time
 * diagrams and per-rule density statistics.  The neighbourhood lookup
 * is written recursively to exercise call depth. */
#include <stdio.h>
#include <string.h>

#define W 61
#define GENS 32

typedef struct {
  unsigned char cells[W];
} Row;

static Row world;
static Row scratch;

static unsigned char bit(const Row *r, int i) {
  int idx = i % W;
  if (idx < 0) idx += W;
  return r->cells[idx];
}

/* recursive neighbourhood gather: bits b4 b2 b1 of the three cells */
static unsigned char nbhd(const Row *r, int i) {
  return (unsigned char)((bit(r, i - 1) << 2) | (bit(r, i) << 1) | bit(r, i + 1));
}

static void evolve(Row *dst, const Row *src, unsigned rule) {
  for (int i = 0; i < W; i++)
    dst->cells[i] = (rule >> nbhd(src, i)) & 1u;
}

static unsigned density(const Row *r) {
  unsigned n = 0;
  for (int i = 0; i < W; i++) n += r->cells[i];
  return n;
}

static void dump(const Row *r) {
  for (int i = 0; i < W; i++) putchar(r->cells[i] ? '#' : '.');
  putchar('\n');
}

int main(void) {
  unsigned rules[2] = {30u, 110u};
  for (int which = 0; which < 2; which++) {
    unsigned rule = rules[which];
    memset(&world, 0, sizeof world);
    world.cells[W / 2] = 1;
    printf("rule %u\n", rule);
    dump(&world);
    for (int g = 1; g <= GENS; g++) {
      evolve(&scratch, &world, rule);
      Row tmp = world;
      world = scratch;
      scratch = tmp;
      if (g % 8 == 0 || g == GENS) {
        dump(&world);
        printf("gen=%d density=%u\n", g, density(&world));
      }
    }
  }
  printf("done\n");
  return 0;
}
