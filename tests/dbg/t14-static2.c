/* L3-DBG2-CG: block-scope static locals -- boundaries and negative cases.
   fa/fb: two functions each with their own `static int n` (gdb must print each
   function's own value); inner: a static local in an inner `{}` block; agg:
   static locals of array and struct type; noStatic: a function with no static
   locals at all (must not pick up anyone else's). */
#include <stdio.h>
struct P { int x; int y; };
int fa(void) { static int n = 10; n++; return n; }
int fb(void) { static int n = 100; n += 2; return n; }
int inner(void) {
  int a = 1;
  { static int deep = 7; deep++; a += deep; }
  return a;
}
int agg(void) {
  static int arr[3] = {1, 2, 3};
  static struct P p = {4, 5};
  arr[0]++;
  p.x++;
  return arr[0] + p.x + p.y + arr[2];
}
int noStatic(int x) { int y = x * 3; return y; }
int main(void) {
  int r1 = fa();
  int r2 = fb();
  int r3 = inner();
  int r4 = agg();
  printf("%d %d %d %d %d\n", r1, r2, r3, r4, noStatic(4));
  return 0;
}
/* EXPECT: 11 102 9 15 12 */
