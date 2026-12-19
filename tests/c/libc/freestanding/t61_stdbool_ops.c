// FEATURES: libc.stdbool.bool lang.type.promotion lang.expr.arith
// MODE: run
#include <stdbool.h>

int main(void) {
  /* bool promotes to int in arithmetic. */
  if (true + true != 2) return 1;
  if (true * 5 != 5) return 2;
  if (false - 1 != -1) return 3;
  if (_Generic(true + 0, int: 1, default: 0) != 1) return 4;
  /* Arrays of bool are byte arrays of 0/1. */
  bool a[4] = {true, false, 3, 0};
  if (sizeof(a) != 4) return 5;
  if (a[0] != 1 || a[1] != 0 || a[2] != 1 || a[3] != 0) return 6;
  /* bool as struct member, in unions and with pointers. */
  struct S { bool flag; int v; };
  struct S s = {true, 7};
  if (!s.flag || s.v != 7) return 7;
  bool *p = &s.flag;
  *p = false;
  if (s.flag) return 8;
  /* Compound assignment narrows back to 0/1. */
  bool c = true;
  c += true;
  if (c != 1) return 9;
  return 0;
}
