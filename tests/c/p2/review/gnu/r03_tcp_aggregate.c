// r03: __builtin_types_compatible_p on struct/union/void/typedef operands.  GCC: identical
// struct/union types are compatible, a typedef names the same type, void is compatible with
// void.  c23cc cannot build the lowering's compound literal for aggregates or void
// ("invalid initializer for an aggregate object").
// FEATURES: lang.gnu.builtins
#include <stdio.h>
struct S { int a; };
struct T { long b; };
union U { int a; long b; };
typedef struct S S_t;
int main(void) {
  printf("%d\n", __builtin_types_compatible_p(struct S, struct S)); /* 1 */
  printf("%d\n", __builtin_types_compatible_p(struct S, struct T)); /* 0 */
  printf("%d\n", __builtin_types_compatible_p(S_t, struct S));      /* 1 */
  printf("%d\n", __builtin_types_compatible_p(int, void));          /* 0 */
  printf("%d\n", __builtin_types_compatible_p(union U, union U));   /* 1 */
  return 0;
}
