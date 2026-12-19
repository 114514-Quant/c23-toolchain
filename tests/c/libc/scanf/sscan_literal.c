// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0, b = 0;
  /* %% matches a literal % */
  if (sscanf("%42", "%%%d", &a) != 1 || a != 42) return 1;
  /* literal characters in the format must match exactly */
  if (sscanf("x=12;y=34", "x=%d;y=%d", &a, &b) != 2) return 2;
  if (a != 12 || b != 34) return 3;
  /* a literal mismatch is a matching failure */
  if (sscanf("y=12", "x=%d", &a) != 0) return 4;
  /* ordinary characters match themselves; whitespace in the format matches
     any amount of whitespace, including none */
  if (sscanf("ab", "ab") != 0) return 5;
  if (sscanf("a b", "a b") != 0) return 6;
  if (sscanf("a  b", "a b") != 0) return 7;
  if (sscanf("ab", "a b") != 0) return 8;
  /* a literal mismatch after a successful conversion leaves the count */
  if (sscanf("1 2", "%d x", &a) != 1) return 9;
  if (sscanf("1 2", "%d %d", &a, &b) != 2 || a != 1 || b != 2) return 10;
  return 0;
}
