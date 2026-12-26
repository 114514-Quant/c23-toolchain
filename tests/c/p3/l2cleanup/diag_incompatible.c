// FEATURES: lang.gnu.attribute
// MODE: compile
// ORACLE: gcc
// CFLAGS: -fpermissive
// DIAG: warning: passing argument 1 of 'closef' from incompatible pointer type .*-Wincompatible-pointer-types
// `&obj` of type `int *` does not match a cleanup parameter of type
// `char *`: -Wincompatible-pointer-types warning, call still inserted.
#include <stdio.h>
void closef(char *p) { (void)p; }
int main(void) {
  int obj __attribute__((cleanup(closef))) = 1;
  return obj - 1;
}
