// FEATURES: lang.decl.static-assert
// C23 6.7.12: enumeration constants are valid operands of the controlling expression.
// ORACLE: any
#include <stdio.h>
enum { LOW = 1, HIGH = 100 };
_Static_assert(HIGH > LOW, "enum order");
_Static_assert(LOW == 1, "enum value");
int main(void) {
  printf("%d\n", HIGH - LOW);
  return 0;
}
