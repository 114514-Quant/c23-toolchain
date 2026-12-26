// FEATURES: lang.prog.numeric lang.prog.data-structures lang.expr.arith lang.expr.bitwise
// FEATURES: lang.expr.relational lang.expr.logical lang.stmt.for lang.stmt.while lang.stmt.if
// FEATURES: lang.stmt.break-continue lang.decl.array-declarator lang.init.array
// FEATURES: lang.decl.struct lang.init.struct lang.init.designated lang.expr.subscript
// FEATURES: lang.expr.compound-assign lang.func.definition lang.func.struct-arg
// EXIT: 0
// ORACLE: any
/* Maze generation and solving.
 * Carves a perfect maze on a 21x11 character grid with an iterative
 * depth-first search driven by a fixed-seed xorshift32 generator, then
 * finds the shortest path from the north-west cell to the south-east
 * cell with breadth-first search and marks it with '*'.  Prints the
 * maze, the path length, and BFS bookkeeping numbers. */
#include <stdio.h>
#include <string.h>

#define CW 10 /* maze cells across */
#define CH 5  /* maze cells down */
#define GW (2 * CW + 1)
#define GH (2 * CH + 1)

typedef struct {
  int x, y;
} Point;

static char maze[GH][GW + 1];
static unsigned char seen[CH][CW];
static Point stack[CH * CW];
static Point queue[CH * CW];
static int prev_of[CH][CW]; /* linear index of predecessor cell, -1 if none */

static unsigned rng_state;

static unsigned xorshift32(void) {
  unsigned x = rng_state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  rng_state = x;
  return x;
}

static int pick(unsigned n) { return (int)(xorshift32() % n); }

static void carve(void) {
  int sp = 0;
  seen[0][0] = 1;
  stack[sp++] = (Point){0, 0};
  while (sp > 0) {
    Point cur = stack[sp - 1];
    /* collect unvisited neighbours */
    Point opts[4];
    int n = 0;
    if (cur.y > 0 && !seen[cur.y - 1][cur.x]) opts[n++] = (Point){cur.x, cur.y - 1};
    if (cur.x + 1 < CW && !seen[cur.y][cur.x + 1]) opts[n++] = (Point){cur.x + 1, cur.y};
    if (cur.y + 1 < CH && !seen[cur.y + 1][cur.x]) opts[n++] = (Point){cur.x, cur.y + 1};
    if (cur.x > 0 && !seen[cur.y][cur.x - 1]) opts[n++] = (Point){cur.x - 1, cur.y};
    if (n == 0) {
      sp--;
      continue;
    }
    Point nxt = opts[pick((unsigned)n)];
    /* knock down the wall between the two cell centres */
    maze[cur.y + nxt.y + 1][cur.x + nxt.x + 1] = ' ';
    seen[nxt.y][nxt.x] = 1;
    stack[sp++] = nxt;
  }
}

static int bfs(void) {
  int qh = 0, qt = 0;
  int visited = 0;
  memset(seen, 0, sizeof seen);
  memset(prev_of, -1, sizeof prev_of);
  queue[qt++] = (Point){0, 0};
  seen[0][0] = 1;
  while (qh < qt) {
    Point cur = queue[qh++];
    visited++;
    if (cur.x == CW - 1 && cur.y == CH - 1) return visited;
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    for (int d = 0; d < 4; d++) {
      int nx = cur.x + dx[d], ny = cur.y + dy[d];
      if (nx < 0 || nx >= CW || ny < 0 || ny >= CH) continue;
      if (seen[ny][nx]) continue;
      if (maze[cur.y + ny + 1][cur.x + nx + 1] != ' ') continue;
      seen[ny][nx] = 1;
      prev_of[ny][nx] = cur.y * CW + cur.x;
      queue[qt++] = (Point){nx, ny};
    }
  }
  return visited;
}

int main(void) {
  rng_state = 0xC0FFEEu;
  memset(maze, '#', sizeof maze - 1);
  for (int y = 0; y < GH; y++) maze[y][GW] = '\0';
  memset(seen, 0, sizeof seen);
  carve();
  int visited = bfs();
  /* walk back from the exit and mark the path */
  int path_len = 0;
  int idx = (CH - 1) * CW + (CW - 1);
  while (idx >= 0) {
    int cy = idx / CW, cx = idx % CW;
    maze[cy * 2 + 1][cx * 2 + 1] = '*';
    path_len++;
    idx = prev_of[cy][cx];
  }
  printf("path_cells=%d bfs_visited=%d\n", path_len, visited);
  for (int y = 0; y < GH; y++) puts(maze[y]);
  return 0;
}
