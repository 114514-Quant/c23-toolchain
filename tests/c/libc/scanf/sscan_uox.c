// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  unsigned u = 0;
  int a = 0;
  /* %u reads decimal */
  if (sscanf("42", "%u", &u) != 1 || u != 42u) return 1;
  /* %u accepts a leading sign like strtoul */
  if (sscanf("-1", "%u", &u) != 1 || u != 4294967295u) return 2;
  /* %o */
  if (sscanf("777", "%o", &u) != 1 || u != 511u) return 3;
  /* %x with and without prefix */
  if (sscanf("ff", "%x", &u) != 1 || u != 255u) return 4;
  if (sscanf("0xff", "%x", &u) != 1 || u != 255u) return 5;
  if (sscanf("0XFF", "%X", &u) != 1 || u != 255u) return 6;
  /* %x stops at non-hex */
  if (sscanf("1g", "%x", &u) != 1 || u != 1u) return 7;
  /* unsigned maximum */
  if (sscanf("4294967295", "%u", &u) != 1 || u != 4294967295u) return 8;
  /* %x into int is allowed */
  if (sscanf("1a", "%x", &a) != 1 || a != 26) return 9;
  return 0;
}
