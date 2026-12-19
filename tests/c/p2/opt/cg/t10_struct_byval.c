// t10_struct_byval: structs passed by value — register-class aggregates (INTEGER/SSE),
// a memory-class aggregate, a nested struct — each combined with scalar arguments,
// plus struct returns.
#include <stdio.h>
// FEATURES: lang.func.struct-arg lang.func.struct-ret lang.decl.struct lang.init.struct
// MODE: run
// CFLAGS: -O2
// ORACLE: gcc
struct S8  { long a, b; };
struct S16 { double x, y; };
struct M24 { long a; double x; long b; };
struct Big { long v[5]; };
struct Nest { struct S8 p; long c; };
static long use_s8(struct S8 s, long k) { return s.a * 3 + s.b * 5 + k; }
static double use_s16(struct S16 s, double k) { return s.x * 2.0 + s.y * 3.0 + k; }
static long use_m24(struct M24 m, long k) { return m.a + (long)m.x + m.b * 7 + k; }
static long use_big(struct Big s, long k) {
  return s.v[0] + s.v[1] + s.v[2] + s.v[3] + s.v[4] + k;
}
static struct S8 mk_s8(long a, long b) { struct S8 r = {a, b}; return r; }
static struct Nest use_nest(struct Nest n, long k) {
  n.p.a += k; n.p.b -= k; n.c += 2 * k;
  return n;
}
int main(void) {
  struct S8 s = {10, 20};
  struct S16 t = {1.5, 2.25};
  struct M24 m = {7, 3.75, 9};
  struct Big bg = {{1, 2, 3, 4, 5}};
  struct Nest n = {{100, 200}, 300};
  long r1 = use_s8(s, 5);
  double r2 = use_s16(t, 0.5);
  long r3 = use_m24(m, 4);
  long r4 = use_big(bg, 6);
  struct S8 s2 = mk_s8(3, 4);
  struct Nest n2 = use_nest(n, 10);
  printf("%ld %ld %ld %ld %ld\n", r1, r3, r4, s2.a * 10 + s2.b, n2.p.a + n2.p.b + n2.c);
  printf("%ld\n", (long)(r2 * 100.0));
  return 0;
}
