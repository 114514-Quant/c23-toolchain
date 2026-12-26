// p2/strdedup/array_copy: initializing a char array from a literal is a COPY.
// The array is an independent object: writing to it must not touch the literal,
// and the literal object used through a pointer keeps its original bytes.
// FEATURES: lang.init.string-array lang.expr.string-literal-obj
#include <stdio.h>
#include <string.h>
int main(void) {
  char arr[] = "mutable";
  static char sarr[] = "static copy";
  const char *lit = "mutable";
  if (arr[0] != 'm' || lit[0] != 'm') return 1;
  arr[0] = 'M';
  arr[6] = 'T';
  if (arr[0] != 'M' || arr[6] != 'T') return 2;
  if (lit[0] != 'm' || lit[6] != 'e') return 3;   // literal unaffected
  if (strcmp(lit, "mutable") != 0) return 4;
  if ((const void *)arr == (const void *)lit) return 5;  // copy, not alias
  sarr[0] = 'S';
  if (sarr[0] != 'S' || strcmp(sarr, "Static copy") != 0) return 6;
  // a second array from the same literal is another independent copy
  char arr2[] = "mutable";
  if (arr2[0] != 'm') return 7;
  arr2[1] = 'X';
  if (arr[1] != 'u' || arr2[1] != 'X') return 8;
  return 0;
}
