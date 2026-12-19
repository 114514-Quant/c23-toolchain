// FEATURES: lang.decl.struct
// struct layout: sizeof / _Alignof / offsetof agree with the ABI
#include <stdio.h>
#include <stddef.h>
struct S { char c; int i; double d; };
struct T { char a; struct S s; short b; };
int main(void) {
  printf("%zu %zu %zu\n", sizeof(struct S), _Alignof(struct S), offsetof(struct S, i));
  printf("%zu %zu\n", offsetof(struct S, d), offsetof(struct T, b));
  printf("%zu\n", sizeof(struct T));
  return 0;
}
