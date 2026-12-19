// FEATURES: libc.stddef.max_align_t lang.decl.alignof lang.expr.sizeof
// MODE: run
// C23 §7.21p2: max_align_t — an object type whose alignment is at least as
// great as that of any scalar type.  x86_64 SysV: 16 (long double).
#include <stddef.h>
#include <stdio.h>

int main(void) {
  size_t a = _Alignof(max_align_t);
  if (a != 16) return 1;
  if (a < _Alignof(long double)) return 2;
  if (a < _Alignof(double)) return 3;
  if (a < _Alignof(long long)) return 4;
  if (a < _Alignof(void *)) return 5;
  if (sizeof(max_align_t) % a != 0) return 6;
  printf("alignof(max_align_t)=%zu sizeof=%zu\n", a, sizeof(max_align_t));
  return 0;
}
