// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// A `goto` out of scope cleans exactly the objects whose declarations
// execution has passed: f(1) skips d's declaration, so only c is cleaned.
// The `return` expression is evaluated BEFORE the cleanups run, so both
// calls return the value of n at the goto/label, not after the cleanups.
#include <stdio.h>
int log_[8], n;
void note(int *p) { log_[n++] = *p; }
int f(int k) {
  int c __attribute__((cleanup(note))) = 20;
  if (k) goto out;
  int d __attribute__((cleanup(note))) = 21;
out:
  return n;                   /* read first; cleanups run after */
}
int main(void) {
  int r0 = f(0);              /* cleans d then c: 21 20 */
  int r1 = f(1);              /* cleans c only: 20 */
  printf("%d %d %d %d\n", r0, log_[0], log_[1], r1);
  return 0;
}
