// FEATURES: lang.decl.alignas lang.std.c11-mode
// MODE: run
// CFLAGS: -std=c11
// ORACLE: any
// C11 6.7.5: `_Alignas` on a tentative definition (a file-scope object declared
// without an initializer) must be honored: the emitted storage keeps the
// requested alignment, repeated tentative declarations keep the strictest
// alignment, and `_Alignof` of the underlying type is unaffected.  64 is large
// enough that a pass cannot be accidental (default alignments are <= 16).
#include <stdio.h>
_Alignas(64) char tarr[64];         /* tentative definition, array type */
_Alignas(64) int tscalar;           /* tentative definition, scalar type */
static _Alignas(64) char tstat[8];  /* tentative definition, internal linkage */
_Alignas(32) int tmax;              /* tentative ... */
_Alignas(64) int tmax;              /* ... strictest wins: 64 */
_Alignas(64) int tmaxr;             /* tentative ... */
_Alignas(32) int tmaxr;             /* ... strictest still wins: 64 */
int tplain;                         /* no _Alignas: type alignment only */
int main(void) {
  int ok = 1;
  ok &= (unsigned long)(void *)tarr % 64 == 0;
  ok &= (unsigned long)(void *)&tscalar % 64 == 0;
  ok &= (unsigned long)(void *)tstat % 64 == 0;
  ok &= (unsigned long)(void *)&tmax % 64 == 0;
  ok &= (unsigned long)(void *)&tmaxr % 64 == 0;
  ok &= (unsigned long)(void *)&tplain % _Alignof(int) == 0;
  ok &= _Alignof(int) == 4 && _Alignof(char) == 1 && _Alignof(double) == 8;
  printf("%d\n", ok);
  return 0;
}
