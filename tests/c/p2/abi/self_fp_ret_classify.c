// p2/abi/self_fp_ret_classify: register-class struct returns of every class pair
// FEATURES: lang.func.struct-ret lang.func.float-args
#include <stdio.h>
struct II { int a, b; };
struct ID { int a; double b; };
struct DI { double a; int b; };
struct DD { double a, b; };
struct FF { float a, b; };
struct IF2 { int a; float b; };
static struct II fII(int x, int y) { struct II r = { x, y }; return r; }
static struct ID fID(int x, double y) { struct ID r = { x, y }; return r; }
static struct DI fDI(double x, int y) { struct DI r = { x, y }; return r; }
static struct DD fDD(double x, double y) { struct DD r = { x, y }; return r; }
static struct FF fFF(float x, float y) { struct FF r = { x, y }; return r; }
static struct IF2 fIF(int x, float y) { struct IF2 r = { x, y }; return r; }
int main(void) {
  struct II a = fII(3, 4);
  struct ID b = fID(3, 0.5);
  struct DI c = fDI(0.5, 3);
  struct DD d = fDD(1.5, 2.5);
  struct FF e = fFF(1.5f, 2.5f);
  struct IF2 f = fIF(3, 0.5f);
  printf("%d %d %d %d %d %d\n", a.a, a.b, b.a, (int)(b.b * 2), (int)c.a, c.b);
  printf("%d %d %d %d %d %d\n", (int)(d.a * 2), (int)(d.b * 2), (int)(e.a * 2), (int)(e.b * 2), f.a, (int)f.b);
  return 0;
}
