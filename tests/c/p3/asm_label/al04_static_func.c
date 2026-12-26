#include <stdio.h>
// FEATURES: lang.gnu.alt-keywords lang.gnu.asm-basic
// ORACLE: gcc
// a static function renamed; reached through its asm symbol from inline asm.
static int sf(void) __asm__("al04_sf_renamed");
static int sf(void) { return 7; }
int main(void) {
  int a = sf();
  int b;
  __asm__ volatile ("call al04_sf_renamed; movl %%eax, %0" : "=r"(b) :: "eax", "memory");
  printf("%d %d\n", a, b);
  return 0;
}
