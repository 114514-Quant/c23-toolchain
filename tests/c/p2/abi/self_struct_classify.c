// p2/abi/self_struct_classify: small structs of every eightbyte class, passed and returned
// FEATURES: lang.func.struct-arg lang.func.struct-ret lang.func.float-args
#include <stdio.h>
struct C2 { char a, b; };
struct S3 { short s; char c; };
struct F1 { float f; };
struct F2 { float x, y; };
struct DC { double d; char c; };
struct CD { char c; double d; };
struct IF { int i; float f; };
struct FI { float f; int i; };
int main(void) {
  struct C2 a = { 1, 2 }, b = { 10, 20 };
  struct S3 s = { 100, 7 };
  struct F1 f = { 2.5f };
  struct F2 g = { 1.5f, 3.5f }, h = { 10.0f, 20.0f };
  struct DC d = { 1.5, 3 };
  struct CD e = { 3, 1.5 };
  struct IF i = { 4, 0.5f };
  struct FI j = { 0.5f, 4 };
  printf("%d %d %d %d\n", a.a + b.a, a.b + b.b, s.s, s.c);
  printf("%d %d %d\n", (int)(f.f * 2), (int)(g.x + h.x), (int)(g.y + h.y));
  printf("%d %d %d %d\n", (int)d.d, d.c, (int)e.d, e.c);
  printf("%d %d %d %d\n", i.i, (int)(i.f * 2), (int)(j.f * 2), j.i);
  return 0;
}
