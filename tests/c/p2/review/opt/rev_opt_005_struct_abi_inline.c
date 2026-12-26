// CFLAGS: -O2
// ORACLE: any
// MODE: run
// FEATURES: lang.opt.o2 lang.opt.inline lang.func.struct-arg lang.func.struct-ret lang.func.struct-ret-large lang.decl.struct
// Review: aggregate arguments/returns through inlined calls. The callee's by-value
// struct is a fresh copy: writes inside the callee must not reach the caller's object,
// and struct-returning calls must compose (f(g(x))).
#include <stdio.h>
struct Small { int a, b; };
struct Big { long x, y, z; };
struct Pair { struct Small in; long tag; };
static struct Small bump(struct Small s) { s.a++; s.b += 2; return s; }
static struct Big grow(struct Big b, long k) { b.x += k; b.y *= 2; b.z = k; return b; }
static long sumbig(struct Big b) { return b.x + b.y + b.z; }
static struct Pair wrap(struct Small s, long t) { struct Pair r; r.in = s; r.tag = t; r.in.a += 10; return r; }
int main(void) {
  struct Small s = {1, 2};
  struct Small r = bump(s);
  printf("%d %d %d %d\n", s.a, s.b, r.a, r.b);
  struct Big b = grow((struct Big){3, 4, 5}, 10);
  printf("%ld %ld %ld\n", b.x, b.y, b.z);
  printf("%ld\n", sumbig(b));
  printf("%ld\n", sumbig(grow(b, 1)));
  struct Pair p = wrap(s, 99);
  printf("%d %d %ld\n", p.in.a, p.in.b, p.tag);
  printf("%d\n", bump(bump(s)).a);
  printf("%d %d\n", s.a, s.b);
  return 0;
}
