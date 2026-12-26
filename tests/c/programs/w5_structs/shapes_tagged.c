// FEATURES: lang.decl.struct lang.decl.union lang.decl.enum lang.decl.typedef
// FEATURES: lang.init.struct lang.init.union lang.init.designated lang.expr.member
// FEATURES: lang.func.struct-arg lang.func.struct-ret lang.func.func-pointer-call
// FEATURES: lang.stmt.switch lang.stmt.for lang.expr.arith
// MODE: run
// EXIT: 0
// ORACLE: any
/* Tagged-union geometry: a Shape is a tag plus a union of three payloads.
 * All areas/perimeters are computed in hundredths (x100) with integer math
 * only, sorted with a function-pointer comparator, and summarized per kind. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { K_CIRCLE, K_RECT, K_TRI, K_COUNT } Kind;

typedef struct { int x, y; } Pt;

typedef struct {
  Kind tag;
  Pt at;                 /* anchor point of the shape */
  union {
    struct { int r; } circle;              /* radius */
    struct { int w, h; } rect;             /* sides */
    struct { int a, b; } tri;              /* right-triangle legs */
  } u;
} Shape;

typedef struct { long w, h; } BBox;

/* --- integer helpers ----------------------------------------------------- */

static long isqrt(long n) {
  if (n <= 0) return 0;
  long x = n, y = (x + 1) / 2;
  while (y < x) { x = y; y = (x + n / x) / 2; }
  return x;
}

static long ipow2(long v) { return v * v; }

/* --- shape operations (all results in hundredths) ------------------------ */

static long shape_area100(const Shape *s) {
  switch (s->tag) {
  case K_CIRCLE: return 314L * ipow2(s->u.circle.r);            /* pi ~ 3.14 */
  case K_RECT:   return 100L * s->u.rect.w * s->u.rect.h;
  case K_TRI:    return 50L * s->u.tri.a * s->u.tri.b;          /* a*b/2 * 100 */
  default:       return -1;
  }
}

static long shape_perim100(const Shape *s) {
  switch (s->tag) {
  case K_CIRCLE: return 628L * s->u.circle.r;                   /* 2*pi ~ 6.28 */
  case K_RECT:   return 200L * (s->u.rect.w + s->u.rect.h);
  case K_TRI: {
    long hyp = isqrt(ipow2(s->u.tri.a) + ipow2(s->u.tri.b));
    return 100L * (s->u.tri.a + s->u.tri.b + hyp);
  }
  default:       return -1;
  }
}

static BBox shape_bbox(const Shape *s) {
  BBox b = {0, 0};
  switch (s->tag) {
  case 0: b.w = b.h = 2L * s->u.circle.r; break;
  case 1: b.w = s->u.rect.w; b.h = s->u.rect.h; break;
  case 2: b.w = s->u.tri.a; b.h = s->u.tri.b; break;
  }
  return b;
}

static const char *kind_name(Kind k) {
  static const char *NAMES[K_COUNT] = { "circle", "rect", "tri" };
  return (k >= 0 && k < K_COUNT) ? NAMES[k] : "?";
}

static void shape_print(const Shape *s) {
  BBox b = shape_bbox(s);
  long a = shape_area100(s), p = shape_perim100(s);
  printf("%-6s at (%d,%d) area=%ld.%02ld perim=%ld.%02ld bbox=%ldx%ld\n",
         kind_name(s->tag), s->at.x, s->at.y,
         a / 100, a % 100, p / 100, p % 100, b.w, b.h);
}

/* --- canvas: a struct holding many shapes -------------------------------- */

typedef struct {
  Shape items[10];
  int n;
} Canvas;

static void canvas_add(Canvas *c, Shape s) {
  if (c->n < 10) c->items[c->n++] = s;
}

static long canvas_total_area100(const Canvas *c) {
  long t = 0;
  for (int i = 0; i < c->n; i++) t += shape_area100(&c->items[i]);
  return t;
}

/* sort shapes by area, ties broken by tag then x, using an insertion sort
 * driven by a function-pointer comparator */
typedef int (*AreaCmp)(const Shape *, const Shape *);

static int cmp_area(const Shape *a, const Shape *b) {
  long da = shape_area100(a), db = shape_area100(b);
  if (da != db) return da < db ? -1 : 1;
  if (a->tag != b->tag) return a->tag < b->tag ? -1 : 1;
  return a->at.x - b->at.x;
}

static void canvas_sort(Canvas *c, AreaCmp cmp) {
  for (int i = 1; i < c->n; i++) {
    Shape key = c->items[i];
    int j = i - 1;
    while (j >= 0 && cmp(&c->items[j], &key) > 0) {
      c->items[j + 1] = c->items[j];
      j--;
    }
    c->items[j + 1] = key;
  }
}

static int canvas_count_kind(const Canvas *c, Kind k) {
  int n = 0;
  for (int i = 0; i < c->n; i++)
    if (c->items[i].tag == k) n++;
  return n;
}

/* --- build a fixed scene and report -------------------------------------- */

int main(void) {
  Canvas cv;
  memset(&cv, 0, sizeof cv);

  canvas_add(&cv, (Shape){ .tag = K_CIRCLE, .at = {1, 2}, .u.circle = { .r = 7 } });
  canvas_add(&cv, (Shape){ .tag = K_RECT,   .at = {0, 0}, .u.rect   = { .w = 4, .h = 9 } });
  canvas_add(&cv, (Shape){ .tag = K_TRI,    .at = {5, 5}, .u.tri    = { .a = 3, .b = 4 } });
  canvas_add(&cv, (Shape){ .tag = K_CIRCLE, .at = {8, 1}, .u.circle = { .r = 1 } });
  canvas_add(&cv, (Shape){ .tag = K_RECT,   .at = {2, 7}, .u.rect   = { .w = 5, .h = 5 } });
  canvas_add(&cv, (Shape){ .tag = K_TRI,    .at = {9, 9}, .u.tri    = { .a = 6, .b = 8 } });
  canvas_add(&cv, (Shape){ .tag = K_CIRCLE, .at = {4, 4}, .u.circle = { .r = 12 } });

  printf("scene: %d shapes, total area %ld.%02ld\n", cv.n,
         canvas_total_area100(&cv) / 100, canvas_total_area100(&cv) % 100);
  for (Kind k = K_CIRCLE; k < K_COUNT; k++)
    printf("  %-6s x%d\n", kind_name(k), canvas_count_kind(&cv, k));

  canvas_sort(&cv, cmp_area);
  printf("sorted by area:\n");
  for (int i = 0; i < cv.n; i++) {
    printf("  %2d. ", i);
    shape_print(&cv.items[i]);
  }

  const Shape *biggest = &cv.items[cv.n - 1];
  printf("biggest: %s area=%ld.%02ld\n", kind_name(biggest->tag),
         shape_area100(biggest) / 100, shape_area100(biggest) % 100);

  /* union size sanity: the union must hold the largest payload */
  printf("sizeof Shape=%zu union=%zu BBox=%zu\n",
         sizeof(Shape), sizeof(((Shape *)0)->u), sizeof(((BBox){0})));
  return 0;
}
