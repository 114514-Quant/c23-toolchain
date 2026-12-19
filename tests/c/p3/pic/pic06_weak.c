// FEATURES: lang.gnu.attr-weak
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
__attribute__((weak)) int wv = 5;
__attribute__((weak)) int wf(int x) { return x + wv; }
int main(void) {
  printf("%d %d\n", wv, wf(10));
  wv = 7;
  printf("%d\n", wf(1));
  return 0;
}
