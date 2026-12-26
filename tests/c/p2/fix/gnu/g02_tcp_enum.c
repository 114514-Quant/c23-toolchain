// g02: __builtin_types_compatible_p on enumerated types.  Two different enumerated
// types are never compatible; an enumerated type is compatible with itself and with
// its underlying integer type (C23 6.7.3.4: each enumerated type has an underlying
// integer type and is compatible with it), so enum E with a negative enumerator is
// compatible with int on this ABI.
// FEATURES: lang.decl.enum lang.gnu.builtins
// MODE: run
#include <stdio.h>
enum E1 { E1_A = -1 };
enum E2 { E2_A = -1 };
typedef enum E1 E1_t;
int main(void) {
  printf("%d\n", __builtin_types_compatible_p(enum E1, enum E1));      /* 1 */
  printf("%d\n", __builtin_types_compatible_p(enum E1, enum E2));      /* 0 */
  printf("%d\n", __builtin_types_compatible_p(enum E1, int));          /* 1 */
  printf("%d\n", __builtin_types_compatible_p(enum E1, unsigned int)); /* 0 */
  printf("%d\n", __builtin_types_compatible_p(E1_t, enum E1));         /* 1 */
  return 0;
}
