#include <stdio.h>
// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// each declarator carries its own label; both renamed symbols are callable.
static int inc(int) __asm__("al12_inc");
static int dec(int) __asm__("al12_dec");
static int inc(int x) { return x + 1; }
static int dec(int x) { return x - 1; }
int main(void) {
  int a, b;
  __asm__ ("movl $10, %%edi\n\tcall al12_inc" : "=a"(a) :: "edi", "cc");
  __asm__ ("movl $10, %%edi\n\tcall al12_dec" : "=a"(b) :: "edi", "cc");
  printf("%d %d\n", a, b);
  return 0;
}
