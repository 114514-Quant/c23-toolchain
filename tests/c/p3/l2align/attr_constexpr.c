// FEATURES: lang.gnu.attr-aligned lang.gnu.alignof-expr
// MODE: run
// ORACLE: gcc
// typedef aligned(N) with general constant-expression arguments: sizeof(type-name),
// _Alignof(type-name), casts and conditional expressions are all evaluated (GCC
// semantics); the resulting requirement propagates to struct members.
#include <stdio.h>
#include <stddef.h>

typedef int t_sz __attribute__((aligned(sizeof(long))));
typedef int t_al __attribute__((aligned(_Alignof(long))));
typedef int t_cast __attribute__((aligned((int)8)));
typedef int t_cond __attribute__((aligned(1 ? 16 : 8)));
typedef int t_shift __attribute__((aligned(1 << 3)));

struct with_cond { char c; t_cond m; };

int main(void) {
  printf("%zu\n", __alignof__(t_sz));
  printf("%zu\n", __alignof__(t_al));
  printf("%zu\n", __alignof__(t_cast));
  printf("%zu\n", __alignof__(t_cond));
  printf("%zu\n", __alignof__(t_shift));
  printf("%zu\n", sizeof(t_sz));            /* size unchanged: 4 */
  printf("%zu\n", offsetof(struct with_cond, m));
  printf("%zu\n", sizeof(struct with_cond));
  return 0;
}
