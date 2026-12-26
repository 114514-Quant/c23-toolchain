// FEATURES: lang.gnu.builtins
// MODE: run
#include <stdio.h>
static int callee(void) {
  void *fp = __builtin_frame_address(0);
  void *rp = __builtin_return_address(0);
  return fp != 0 && rp != 0;
}
int main(void) {
  printf("%d\n", callee());
  printf("%d\n", __builtin_frame_address(0) != 0);
  return 0;
}
