// FEATURES: lang.gnu.attribute lang.decl.attributes
// MODE: run
#include <stdio.h>
__attribute__((unused)) static int dead_global;
static int __attribute__((unused)) dead_global2;
__attribute__((unused)) static int f(void) { return 1; }
struct __attribute__((unused)) S { int a __attribute__((unused)); int b; };
enum __attribute__((unused)) E { E1 __attribute__((unused)), E2 = 4 };
typedef int __attribute__((unused)) myint;
int main(int argc __attribute__((unused)), char **argv __attribute__((unused))) {
  struct S s = {1, 2};
  printf("%d %d %d %d\n", f(), s.b, E2, (int)sizeof(myint));
  return 0;
}
