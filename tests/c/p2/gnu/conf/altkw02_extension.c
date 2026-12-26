// FEATURES: lang.gnu.alt-keywords lang.std.gnu-ext-pre23
// MODE: run
// __extension__ suppresses pedantic diagnostics and is otherwise transparent.
#include <stdio.h>
__extension__ long long big = 1234567890123LL;
__extension__ int hex_ext(void) { return 0xabcdef; }
int main(void) {
  __extension__ long long l = ({ 1LL << 40; });
  int x = __extension__ ({ 42; });
  printf("%lld\n", big);
  printf("%d\n", hex_ext());
  printf("%lld %d\n", l, x);
  return 0;
}
