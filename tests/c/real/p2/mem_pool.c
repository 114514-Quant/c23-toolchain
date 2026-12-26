/* mem_pool.c - driver: bump arena and fixed-block pool in action.
 *
 * Exercises both sub-allocators over static buffers: aligned bumps,
 * exhaustion and reset, watermark rollback, LIFO pool recycling and
 * a pseudo-random stress loop whose every free re-verifies the tag
 * written at allocation time.  Each check prints a verdict, so the
 * expected output pins allocator behaviour exactly.
 */
#include <stdio.h>
#include <string.h>

#include "aux/mem_pool.h"

// FEATURES: lang.prog.real-c11 lang.prog.multi-file lang.prog.data-structures lang.std.c11-mode lang.decl.struct lang.decl.static-assert lang.decl.inline lang.expr.sizeof
// CFLAGS: -std=c11
// FILES: aux/mem_pool.c

static unsigned char arena_buf[4096];
static unsigned char pool_buf[64 * 32];

/* The pool embeds an int free-list link in every 32-byte block. */
_Static_assert(64 * 32 / 64 == 32, "pool block size");
_Static_assert(sizeof(int) <= 32, "free-list link fits in a block");

static int checks_failed;

static void check(int cond, const char *name) {
  printf("%s: %s\n", name, cond ? "ok" : "FAIL");
  if (!cond)
    checks_failed++;
}

static unsigned long rng_state = 1;

static unsigned int lcg(void) {
  rng_state = rng_state * 1103515245UL + 12345UL;
  return (unsigned int)(rng_state >> 16);
}

static void test_arena_basic(void) {
  Arena a;
  unsigned char *p1, *p2, *p3, *p4;
  int ok = 1;

  arena_init(&a, arena_buf, sizeof arena_buf);
  p1 = arena_alloc(&a, 100, 1);
  p2 = arena_alloc(&a, 100, 8);
  p3 = arena_alloc(&a, 333, 16);
  p4 = arena_alloc(&a, 1000, 4);
  printf("arena offsets: %d %d %d %d\n", (int)(p1 - arena_buf),
         (int)(p2 - arena_buf), (int)(p3 - arena_buf),
         (int)(p4 - arena_buf));
  ok = p1 == arena_buf && (p2 - arena_buf) % 8 == 0 &&
       (p3 - arena_buf) % 16 == 0 && (p4 - arena_buf) % 4 == 0;
  check(ok, "arena alignment");
  check(arena_spare(&a) == sizeof arena_buf - 1544, "arena spare");
}

static void test_arena_edges(void) {
  Arena a;
  unsigned char *p, *q;

  arena_init(&a, arena_buf, sizeof arena_buf);
  p = arena_alloc(&a, 3, 0);
  q = arena_alloc(&a, 5, 1);
  check(p != 0 && q == p + 3, "arena unaligned run");
  check(arena_alloc(&a, 0, 8) == 0, "arena zero-size rejected");
  check(a.fails == 1, "arena zero-size counted");
  printf("arena edges: used=%d\n", (int)a.used);
}

static void test_arena_exhaust(void) {
  Arena a;
  unsigned char *b;
  int n = 0;

  arena_init(&a, arena_buf, sizeof arena_buf);
  while ((b = arena_alloc(&a, 512, 16)) != 0)
    n++;
  printf("arena exhausted: chunks=%d used=%d fails=%d\n", n, (int)a.used,
         a.fails);
  check(n == 8 && a.used == 4096 && a.fails == 1, "arena exhaustion");
  arena_reset(&a);
  b = arena_alloc(&a, 512, 16);
  check(b == arena_buf, "arena reuse after reset");
}

static void test_arena_watermark(void) {
  Arena a;
  unsigned char *p, *q, *r;
  size_t mark;
  int i, ok = 1;

  arena_init(&a, arena_buf, sizeof arena_buf);
  p = arena_alloc(&a, 64, 8);
  for (i = 0; i < 64; i++)
    p[i] = (unsigned char)i;
  mark = a.used;
  q = arena_alloc(&a, 128, 4);
  r = arena_alloc(&a, 200, 1);
  memset(r, 0x5A, 200);
  a.used = mark;
  q = arena_alloc(&a, 300, 8);
  printf("watermark: mark=%d reused=%d\n", (int)mark, (int)(q - arena_buf));
  check(q == arena_buf + 64, "watermark rollback");
  for (i = 0; i < 64; i++)
    if (p[i] != (unsigned char)i)
      ok = 0;
  check(ok, "watermark preserved");
}

static void test_pool_basic(void) {
  Pool pp;
  unsigned char *blk[64];
  unsigned char *again[32];
  int i, ok;

  pool_init(&pp, pool_buf, 64, 32);
  for (i = 0; i < 64; i++) {
    blk[i] = pool_alloc(&pp);
    memset(blk[i], i + 1, 32);
  }
  check(pp.in_use == 64, "pool filled");
  check(pool_alloc(&pp) == 0, "pool exhausted");
  for (i = 0; i < 64; i += 2)
    pool_free(&pp, blk[i]);
  check(pp.in_use == 32, "pool halved");
  ok = 1;
  for (i = 1; i < 64; i += 2)
    if (blk[i][0] != (unsigned char)(i + 1) ||
        blk[i][31] != (unsigned char)(i + 1))
      ok = 0;
  check(ok, "pool survivors");
  ok = 1;
  for (i = 0; i < 64; i += 2) {
    again[i / 2] = pool_alloc(&pp);
    if (again[i / 2] != pool_buf + (size_t)(62 - i) * 32)
      ok = 0;
  }
  check(ok, "pool lifo order");
  check(pp.in_use == 64, "pool refilled");
  for (i = 1; i < 64; i += 2)
    pool_free(&pp, blk[i]);
  for (i = 0; i < 32; i++)
    pool_free(&pp, again[i]);
  check(pp.in_use == 0, "pool drained");
  printf("pool fails: %d\n", pp.fails);
}

static void test_pool_edges(void) {
  Pool pp;
  unsigned char *b;
  int i;

  pool_init(&pp, pool_buf, 3, 32);
  b = pool_alloc(&pp);
  check(b == pool_buf, "pool first block");
  pool_free(&pp, 0);
  check(pp.in_use == 1, "pool null free ignored");
  pool_free(&pp, b);
  for (i = 0; i < 3; i++) {
    b = pool_alloc(&pp);
    check(b == pool_buf + (size_t)i * 32, "pool cycle order");
  }
  check(pool_alloc(&pp) == 0, "pool small exhaust");
}

static void test_pool_stress(void) {
  Pool pp;
  unsigned char *slot[16];
  int i, k, allocs = 0, frees = 0, verifies = 0, ok = 1;
  unsigned char tag;

  for (i = 0; i < 16; i++)
    slot[i] = 0;
  pool_init(&pp, pool_buf, 64, 32);
  rng_state = 12345;
  for (i = 0; i < 500; i++) {
    k = (int)(lcg() % 16);
    tag = (unsigned char)(k * 7 + 3);
    if (slot[k] != 0) {
      if (slot[k][0] != tag || slot[k][31] != tag)
        ok = 0;
      verifies++;
      frees++;
      pool_free(&pp, slot[k]);
      slot[k] = 0;
    } else {
      slot[k] = pool_alloc(&pp);
      if (slot[k] != 0) {
        memset(slot[k], tag, 32);
        allocs++;
      }
    }
  }
  for (k = 0; k < 16; k++) {
    if (slot[k] != 0) {
      tag = (unsigned char)(k * 7 + 3);
      if (slot[k][0] != tag || slot[k][31] != tag)
        ok = 0;
      verifies++;
      frees++;
      pool_free(&pp, slot[k]);
    }
  }
  printf("stress: allocs=%d frees=%d verifies=%d\n", allocs, frees,
         verifies);
  check(ok, "stress tags");
  check(pp.in_use == 0, "stress drained");
}

int main(void) {
  test_arena_basic();
  test_arena_edges();
  test_arena_exhaust();
  test_arena_watermark();
  test_pool_basic();
  test_pool_edges();
  test_pool_stress();
  if (checks_failed == 0)
    printf("mem_pool: all checks passed\n");
  else
    printf("mem_pool: %d checks FAILED\n", checks_failed);
  return checks_failed;
}
