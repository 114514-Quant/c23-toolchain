// FEATURES: lang.init.empty-braces
// MODE: run
// ORACLE: any
#include <stdio.h>
struct S { int a; char b; double c; };
struct Inner { int x; };
struct Outer { struct Inner in; int arr[3]; };
int main(void) {
  struct S s = {};
  struct Outer o = {};
  printf("%d %d %d %d %d\n", s.a, (int)s.b, (int)o.in.x, o.arr[0], o.arr[2]);
  return 0;
}
