// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// `break` out of a loop cleans the loop-body object at the break point;
// the enclosing objects are cleaned later, at function exit.
#include <stdio.h>

int log_[8], n;
void note(int *p) { log_[n++] = *p; }

void h(void) {
  int a __attribute__((cleanup(note))) = 9;
  int b __attribute__((cleanup(note))) = 8;
  for (int i = 0; i < 3; i++) {
    int c __attribute__((cleanup(note))) = i;
    if (i == 1) break;
  }
  log_[n++] = 50;             /* c (i=1) cleaned by the break */
}

int main(void) {
  h();                        /* cleans c, then b then a at h's exit */
  for (int i = 0; i < n; i++) printf(i ? " %d" : "%d", log_[i]);
  printf("\n");
  return 0;
}
