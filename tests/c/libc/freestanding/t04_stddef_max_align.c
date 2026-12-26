// FEATURES: libc.stddef.max_align_t lang.decl.alignof
// MODE: run
#include <stddef.h>
#include <stdalign.h>

int main(void) {
  /* max_align_t has the greatest fundamental alignment: 16 on x86-64. */
  if (alignof(max_align_t) != 16) return 1;
  if (sizeof(max_align_t) < 16) return 2;
  /* At least as aligned as every fundamental type. */
  if (alignof(max_align_t) < alignof(long long)) return 3;
  if (alignof(max_align_t) < alignof(long double)) return 4;
  if (alignof(max_align_t) < alignof(double)) return 5;
  if (alignof(max_align_t) < alignof(void *)) return 6;
  /* An actual object of max_align_t is suitably aligned. */
  static max_align_t m;
  if (((unsigned long)&m) % alignof(max_align_t) != 0) return 7;
  return 0;
}
