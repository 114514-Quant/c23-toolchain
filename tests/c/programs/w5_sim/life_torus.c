// FEATURES: lang.prog.numeric lang.prog.data-structures lang.expr.arith lang.expr.relational
// FEATURES: lang.expr.logical lang.stmt.for lang.stmt.while lang.stmt.if lang.stmt.for-decl
// FEATURES: lang.decl.array-declarator lang.init.array lang.init.designated lang.decl.struct
// FEATURES: lang.init.struct lang.expr.subscript lang.expr.compound-assign lang.func.definition
// EXIT: 0
// ORACLE: any
/* Conway's Game of Life on a 40x20 torus.
 * Seeds a glider, a blinker, a block and an r-pentomino, runs 120
 * generations with wrap-around neighbours, and reports the population
 * every 15 generations, the final board, and a position-weighted
 * checksum of the live cells.  Everything is integer-only and fully
 * deterministic. */
#include <stdio.h>
#include <string.h>

#define W 40
#define H 20
#define GENS 120
#define REPORT 15

typedef struct {
  int x, y;
} Cell;

typedef struct {
  int n;
  Cell cells[5];
} Shape;

static Shape mkshape(const int *dx, const int *dy, int n) {
  Shape s;
  s.n = n;
  for (int i = 0; i < n; i++) {
    s.cells[i].x = dx[i];
    s.cells[i].y = dy[i];
  }
  return s;
}

static unsigned char grid[H][W];
static unsigned char nextg[H][W];

static void place(Shape s, int ox, int oy) {
  for (int i = 0; i < s.n; i++) {
    int x = ((ox + s.cells[i].x) % W + W) % W;
    int y = ((oy + s.cells[i].y) % H + H) % H;
    grid[y][x] = 1;
  }
}

static int wrap(int v, int m) {
  if (v < 0) return v + m;
  if (v >= m) return v - m;
  return v;
}

static unsigned popcount(void) {
  unsigned n = 0;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      n += grid[y][x];
  return n;
}

static void step(void) {
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      int neighbours = 0;
      for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
          if (dx == 0 && dy == 0) continue;
          int nx = wrap(x + dx, W);
          int ny = wrap(y + dy, H);
          neighbours += grid[ny][nx];
        }
      }
      if (grid[y][x])
        nextg[y][x] = (neighbours == 2 || neighbours == 3);
      else
        nextg[y][x] = (neighbours == 3);
    }
  }
  memcpy(grid, nextg, sizeof grid);
}

static void print_board(void) {
  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) putchar(grid[y][x] ? '#' : '.');
    putchar('\n');
  }
}

int main(void) {
  static const int gx[5] = {0, 1, 2, 2, 1};
  static const int gy[5] = {1, 1, 1, 0, -1}; /* glider heading up-right */
  static const int bx[3] = {-1, 0, 1};
  static const int by3[1] = {0};
  static const int kx[4] = {0, 1, 0, 1};
  static const int ky[4] = {0, 0, 1, 1};
  static const int rx[5] = {0, 0, 0, 1, -1};
  static const int ry[5] = {0, 1, 0, 1, -1};

  memset(grid, 0, sizeof grid);
  place(mkshape(gx, gy, 5), 2, 2);
  place(mkshape(bx, by3, 3), 30, 10); /* horizontal blinker */
  place(mkshape(kx, ky, 4), 10, 15);  /* still-life block */
  place(mkshape(rx, ry, 5), 20, 8);   /* r-pentomino */

  unsigned long long checksum = 0;
  for (int g = 0; g <= GENS; g++) {
    if (g % REPORT == 0) printf("pop[%d]=%u\n", g, popcount());
    if (g == GENS) break;
    step();
  }
  print_board();
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      if (grid[y][x]) checksum += (unsigned)(y * W + x);
  printf("final_pop=%u\n", popcount());
  printf("checksum=%llu\n", checksum % 1000003ull);
  return 0;
}
