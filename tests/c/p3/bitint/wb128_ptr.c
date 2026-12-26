// FEATURES: lang.type.bitint lang.expr.pointer-arith
// MODE: run
// ORACLE: clang
/* Pointers to _BitInt(128): dereference, pointer arithmetic. */
#include <stdio.h>
int main(void) {
  _BitInt(128) a = 0x11112222333344445555666677778888wb;
  _BitInt(128) *p = &a;
  *p = *p + 1;
  _BitInt(128) arr[2] = { 10, 20 };
  _BitInt(128) *q = arr;
  q[1] = q[0] * 3;
  _BitInt(128) **pp = &p;
  **pp = **pp - 1;
  printf("%d %d %lld\n", (int)(*p == a), (int)(q[1] == 30), (long long)(a % 1000));
  return 0;
}
