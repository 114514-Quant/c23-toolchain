// FEATURES: lang.type.bool
// MODE: run
// ORACLE: any
// C23 6.7.10: bool arrays and members initialize with true/false
#include <stdbool.h>
#include <stdio.h>
struct flags { bool on; bool big; };
int main(void) {
  bool arr[3] = { true, false, true };
  struct flags f = { false, true };
  printf("%d%d%d\n", arr[0], arr[1], arr[2]);
  printf("%d %d\n", f.on, f.big);
  printf("%zu\n", sizeof arr);
  return 0;
}
