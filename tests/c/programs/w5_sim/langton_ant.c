// FEATURES: lang.prog.numeric lang.prog.data-structures lang.expr.arith lang.expr.relational
// FEATURES: lang.expr.logical lang.stmt.switch lang.stmt.switch-fallthrough lang.stmt.while
// FEATURES: lang.stmt.if lang.stmt.break-continue lang.decl.enum lang.decl.struct
// FEATURES: lang.decl.array-declarator lang.init.array lang.init.designated lang.expr.subscript
// EXIT: 0
// ORACLE: any
/* Langton's ant on a 40x20 torus.
 * A black square turns the ant left, a white square turns it right;
 * the flipped square changes colour.  Runs 2000 steps from the centre
 * heading east, then reports the number of black cells, the ant's final
 * cell and heading, and the occupied rows of the board. */
#include <stdio.h>
#include <string.h>

#define W 40
#define H 20
#define STEPS 2000

typedef enum { EAST = 0, SOUTH = 1, WEST = 2, NORTH = 3 } Heading;

typedef struct {
  int x, y;
  Heading h;
} Ant;

static unsigned char cell[H][W];

static Heading turn(Heading h, int left) {
  /* switch with fallthrough over the four headings */
  switch (h) {
  case EAST:
    return left ? NORTH : SOUTH;
  case SOUTH:
    return left ? EAST : WEST;
  case WEST:
    return left ? SOUTH : NORTH;
  case NORTH:
    return left ? WEST : EAST;
  }
  return h;
}

static int wrap(int v, int m) {
  if (v < 0) return v + m;
  if (v >= m) return v - m;
  return v;
}

static const char *heading_name(Heading h) {
  static const char *names[4] = {"east", "south", "west", "north"};
  return names[h];
}

int main(void) {
  Ant ant = {W / 2, H / 2, EAST};
  memset(cell, 0, sizeof cell);

  for (int s = 0; s < STEPS; s++) {
    unsigned char black = cell[ant.y][ant.x];
    ant.h = turn(ant.h, black != 0);
    cell[ant.y][ant.x] = !black;
    static const int dx[4] = {1, 0, -1, 0};
    static const int dy[4] = {0, 1, 0, -1};
    ant.x = wrap(ant.x + dx[ant.h], W);
    ant.y = wrap(ant.y + dy[ant.h], H);
  }

  unsigned black_count = 0;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      black_count += cell[y][x];
  printf("steps=%d black=%u\n", STEPS, black_count);
  printf("ant=(%d,%d) heading=%s\n", ant.x, ant.y, heading_name(ant.h));

  for (int y = 0; y < H; y++) {
    int any = 0;
    for (int x = 0; x < W && !any; x++) any = cell[y][x];
    if (!any) continue;
    printf("row %02d|", y);
    for (int x = 0; x < W; x++) putchar(cell[y][x] ? '#' : '.');
    putchar('|');
    int run = 0, best = 0;
    for (int x = 0; x < W; x++) {
      if (cell[y][x]) {
        run++;
        if (run > best) best = run;
      } else {
        run = 0;
      }
    }
    printf(" longest_run=%d\n", best);
  }
  return 0;
}
