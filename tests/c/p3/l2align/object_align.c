// FEATURES: lang.gnu.attr-aligned lang.gnu.alignof-expr lang.decl.alignas
// MODE: run
// ORACLE: gcc
// Objects of a typedef'd aligned type are over-aligned: locals, globals and
// arrays are placed on an 8-byte boundary; `alignas` can raise it further.
// An array of the aligned scalar typedef itself is rejected (element size 4,
// alignment 8: "alignment of array elements is greater than element size"),
// so the array positive case uses a type whose size equals its alignment.
#include <stdio.h>

typedef int ai8 __attribute__((aligned(8)));
typedef struct { int lo, hi; } pair8 __attribute__((aligned(8)));

ai8 g;                    /* global: 8-byte aligned */
pair8 gparr[3];           /* element size 8, alignment 8: legal array */

int main(void) {
  ai8 x;                  /* local: 8-byte aligned */
  _Alignas(16) ai8 y;     /* alignas raises to 16 */
  pair8 p0 = { 1, 2 };
  printf("%d\n", ((unsigned long)&x % 8) == 0);
  printf("%d\n", ((unsigned long)&y % 16) == 0);
  printf("%d\n", ((unsigned long)&g % 8) == 0);
  printf("%zu\n", sizeof gparr[0]);      /* 8: the two int members themselves occupy 8 bytes */
  printf("%zu\n", sizeof gparr);           /* 24 */
  printf("%d\n", ((unsigned long)&gparr[1] % 8) == 0);
  printf("%d\n", (unsigned long)&gparr[1] - (unsigned long)&gparr[0] == sizeof gparr[0]);
  printf("%d\n", (unsigned long)&gparr[2] - (unsigned long)&gparr[0] == 2 * sizeof gparr[0]);
  printf("%zu\n", sizeof x);             /* 4 */
  return 0;
}
