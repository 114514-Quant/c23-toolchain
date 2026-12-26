// FEATURES: libc.stddef.offsetof lang.decl.struct lang.expr.offsetof lang.expr.const-expr
// MODE: run
// C23 §7.21p5: offsetof(type, member-designator) — size_t, integer constant
// expression; member-designator may index arrays and chain members.
#include <stddef.h>

struct S { char c; int i; double d; char t[6]; };
struct Outer { char o; struct S s; };
struct Arr { char pre; int m[3]; };

int main(void) {
  /* Usable in constant expressions / array bounds. */
  static int check1[(int)offsetof(struct S, i)];
  static int check2[offsetof(struct S, d)];
  if (_Generic(offsetof(struct S, c), size_t: 1, default: 0) != 1) return 1;
  if (offsetof(struct S, c) != 0) return 2;
  if (offsetof(struct S, i) != 4) return 3;
  if (offsetof(struct S, d) != 8) return 4;
  if (offsetof(struct S, t) != 16) return 5;
  if (offsetof(struct Outer, o) != 0) return 6;
  if (offsetof(struct Outer, s) != 8) return 7;
  if (offsetof(struct Outer, s.d) != 16) return 8;
  if (offsetof(struct Arr, m) != 4) return 9;
  if (offsetof(struct Arr, m[2]) != 12) return 10;
  /* Runtime agreement with the real layout. */
  struct S s;
  if ((char *)&s.i - (char *)&s != (long)offsetof(struct S, i)) return 11;
  if ((char *)&s.d - (char *)&s != (long)offsetof(struct S, d)) return 12;
  if (sizeof(check1) / sizeof(check1[0]) != 4) return 13;
  if (sizeof(check2) / sizeof(check2[0]) != 8) return 14;
  return 0;
}
