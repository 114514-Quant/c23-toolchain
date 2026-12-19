// FEATURES: lang.decl.alignas lang.std.c23-mode
// MODE: run
// CFLAGS: -std=c23
// ORACLE: any
// C23 6.7.5: same as the C11 case — `_Alignas` on a tentative definition
// (file-scope object without initializer) must reach the emitted storage, and
// repeated declarations keep the strictest alignment.  64 rules out accidental
// alignment; `_Alignof` results are unaffected.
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
  ok &= (unsigned long)(void *)&tplain % _Alignof(int) == 0;
  ok &= _Alignof(int) == 4 && _Alignof(char) == 1 && _Alignof(double) == 8;
  printf("%d\n", ok);
  return 0;
}
