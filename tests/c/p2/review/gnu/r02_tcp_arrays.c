// r02: __builtin_types_compatible_p on array types.  GCC: two array types are compatible
// when their element types are compatible and the sizes match; an incomplete array type is
// compatible with the corresponding completed one.  c23cc cannot build the lowering's
// compound literal of an array type ("invalid initializer for an aggregate object").
// FEATURES: lang.gnu.builtins
#include <stdio.h>
int main(void) {
  printf("%d\n", __builtin_types_compatible_p(int[5], int[5]));   /* 1 */
  printf("%d\n", __builtin_types_compatible_p(int[5], int[6]));   /* 0 */
  printf("%d\n", __builtin_types_compatible_p(int[], int[5]));    /* 1 */
  printf("%d\n", __builtin_types_compatible_p(char[3], char[3])); /* 1 */
  return 0;
}
