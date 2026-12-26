// FEATURES: lang.init.struct lang.decl.anon-member
#include <stdio.h>
struct S { int tag; union { int i; struct { short a, b; }; }; };
int main(void) {
  struct S s1 = {1, {.i = 42}};
  struct S s2 = {2, {.a = 7, .b = 8}};
  struct S s3 = {3, 9};
  printf("%d %d\n", s1.tag, s1.i);
  printf("%d %d %d\n", s2.tag, s2.a, s2.b);
  printf("%d %d\n", s3.tag, s3.i);
  return 0;
}
