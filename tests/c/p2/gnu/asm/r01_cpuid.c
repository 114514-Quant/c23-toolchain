// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
int main(void) {
  /* cpuid with the four fixed registers a/b/c/d (leaf 1 in %rax) */
  unsigned a = 1, b = 0, c = 0, d = 0;
  __asm__ volatile ("cpuid"
                    : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
  /* every x86-64 host reports SSE3 (ECX bit 0) and a nonzero version in %eax */
  printf("sse3=%u nz=%u\n", c & 1u, a != 0u);
  return 0;
}
