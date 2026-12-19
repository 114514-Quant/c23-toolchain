// FEATURES: pp.warning
// ORACLE: any
// C23 6.10.7p2: #warning requires a diagnostic but does not stop translation;
// the program must still compile and run.
#include <stdio.h>
#warning this is a warning
int main(void) {
  puts("ok");
  return 0;
}
