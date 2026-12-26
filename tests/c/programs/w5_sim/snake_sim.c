// FEATURES: lang.expr.arith lang.expr.relational lang.expr.logical lang.stmt.for
// FEATURES: lang.stmt.while lang.stmt.if lang.stmt.switch lang.stmt.break-continue
// FEATURES: lang.decl.array-declarator lang.init.array lang.init.designated lang.decl.struct
// FEATURES: lang.init.struct lang.expr.subscript lang.expr.compound-assign
// FEATURES: lang.func.definition lang.func.struct-arg lang.func.struct-ret lang.func.recursion
// EXIT: 0
// ORACLE: any
/* Snake on a 24x12 torus driven by a scripted turn sequence.
 * The snake starts with length 3 heading east; every 7th step it turns
 * (direction taken from a fixed-seed xorshift32 bit), food pellets sit
 * at fixed positions and grow the snake when eaten.  Runs 220 steps and
 * prints the final length, head position, food log and the board. */
#include <stdio.h>

#define W 24
#define H 12
#define STEPS 220
#define MAXLEN 96

typedef struct {
  int x, y;
} Point;

typedef struct {
  Point body[MAXLEN];
  int len;
  int dir; /* 0 east, 1 south, 2 west, 3 north */
} Snake;

static Snake snake;
static Point food[4] = {{18, 2}, {3, 9}, {12, 6}, {21, 10}};
static int eaten[4];
static int eaten_count;
static unsigned rng = 20261215u;

static unsigned xorshift32(void) {
  unsigned x = rng;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  rng = x;
  return x;
}

static int wrap(int v, int m) {
  if (v < 0) return v + m;
  if (v >= m) return v - m;
  return v;
}

static int self_collision(Point head) {
  for (int i = 1; i < snake.len; i++)
    if (snake.body[i].x == head.x && snake.body[i].y == head.y) return 1;
  return 0;
}

static int food_at(Point p) {
  for (int i = 0; i < 4; i++)
    if (!eaten[i] && food[i].x == p.x && food[i].y == p.y) return i;
  return -1;
}

/* recursive sum of Manhattan distances to the remaining food */
static int food_distance(Point p, int i) {
  if (i >= 4) return 0;
  int d = 0;
  if (!eaten[i]) {
    int dx = food[i].x - p.x, dy = food[i].y - p.y;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    d = dx + dy;
  }
  return d + food_distance(p, i + 1);
}

int main(void) {
  snake.len = 3;
  snake.dir = 0;
  for (int i = 0; i < 3; i++) {
    snake.body[i].x = 5 - i;
    snake.body[i].y = 6;
  }

  for (int step = 1; step <= STEPS; step++) {
    if (step % 7 == 0) {
      unsigned bit = xorshift32() & 1u;
      snake.dir = (snake.dir + (bit ? 1 : 3)) % 4;
    }
    static const int dx[4] = {1, 0, -1, 0};
    static const int dy[4] = {0, 1, 0, -1};
    Point head = snake.body[0];
    head.x = wrap(head.x + dx[snake.dir], W);
    head.y = wrap(head.y + dy[snake.dir], H);
    if (self_collision(head)) {
      printf("crashed at step %d\n", step);
      return 1;
    }
    int grew = 0;
    int fi = food_at(head);
    if (fi >= 0) {
      eaten[fi] = 1;
      eaten_count++;
      grew = 1;
    }
    if (!grew && snake.len < MAXLEN) {
      for (int i = snake.len - 1; i > 0; i--) snake.body[i] = snake.body[i - 1];
    } else if (grew && snake.len < MAXLEN) {
      for (int i = snake.len; i > 0; i--) snake.body[i] = snake.body[i - 1];
      snake.len++;
    }
    snake.body[0] = head;
  }

  printf("steps=%d length=%d eaten=%d\n", STEPS, snake.len, eaten_count);
  printf("head=(%d,%d) dir=%d\n", snake.body[0].x, snake.body[0].y, snake.dir);
  printf("food_distance=%d\n", food_distance(snake.body[0], 0));
  for (int i = 0; i < 4; i++) printf("eaten%d=%d\n", i, eaten[i]);

  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) putchar('.');
    putchar('\n');
  }
  return 0;
}
