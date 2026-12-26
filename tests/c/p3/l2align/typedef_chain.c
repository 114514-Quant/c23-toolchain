// FEATURES: lang.gnu.attr-aligned lang.gnu.alignof-expr
// MODE: run
// ORACLE: gcc
// A typedef alias chain inherits the alignment of the aliased typedef; a new
// `aligned(N)` on the alias raises it again (max of the requirements). An
// array of the aligned scalar typedef is rejected (element size < alignment),
// so the array case uses a size-8/align-8 struct typedef chain.
#include <stdio.h>

typedef int ai8 __attribute__((aligned(8)));
typedef ai8 ai8b;                       /* inherits 8 */
typedef ai8 ai16 __attribute__((aligned(16)));  /* max(8, 16) = 16 */
typedef ai16 ai16b;                     /* inherits 16 */
typedef struct { int a, b; } s8 __attribute__((aligned(8)));
typedef s8 s8b;                         /* inherits 8 */

int main(void) {
  printf("%zu\n", __alignof__(ai8b));
  printf("%zu\n", __alignof__(s8b[2]));    /* array of size-8/align-8 elements */
  printf("%zu\n", __alignof__(ai16));
  printf("%zu\n", __alignof__(ai16b));
  printf("%zu\n", sizeof(ai8));            /* size unchanged: 4 */
  return 0;
}
