// FEATURES: lang.gnu.asm-extended
// MODE: run
// Several new modifiers in one template: %n displacement, %p bare symbol,
// %a address form, and the existing %b/%w/%k/%q size modifiers.
#include <stdio.h>
int main(void) {
  static int obj = 99;
  int v = 0;
  __asm__ ("movl %" "a1, %k0" : "=r"(v) : "i"(&obj));
  int *p = 0;
  __asm__ ("leaq %p1(%%rip), %q0" : "=r"(p) : "i"(&obj));
  int arr[2] = {7, 8};
  int w = 0;
  __asm__ ("movw %w1, %w0" : "=r"(w) : "r"((short)(arr[0] * 100)));
  unsigned char by = 0, sb = 200;
  __asm__ ("movb %b1, %b0" : "=Q"(by) : "r"(sb));
  printf("%d %d %d %d\n", v, p == &obj, w, (unsigned)by);
  return 0;
}
