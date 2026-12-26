// FEATURES: lang.gnu.builtins
// ORACLE: gcc
#include <stdio.h>
static int callee(int depth) {
  void *fp = __builtin_frame_address(0);
  void *rp = __builtin_return_address(0);
  if (depth > 0)
    return callee(depth - 1) + 1;
  return fp != 0 && rp != 0 ? 1 : 0;
}
static int other(void) {
  return __builtin_frame_address(0) != 0 && __builtin_return_address(0) != 0;
}
int main(void) {
  printf("%d\n", callee(2));
  printf("%d\n", other());
  printf("%d\n", __builtin_frame_address(0) != 0);
  return 0;
}
