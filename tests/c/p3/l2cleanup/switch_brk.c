// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// `break` out of a `switch` cleans objects of scopes inside the switch body.
#include <stdio.h>
int log_[8], n;
void note(int *p) { log_[n++] = *p; }
int f(int k) {
  int a __attribute__((cleanup(note))) = 1;
  switch (k) {
    case 0: {
      int b __attribute__((cleanup(note))) = 2;
      break;                  /* cleans b */
    }
    case 1: break;            /* no inner object */
  }
  return 0;                   /* cleans a */
}
int main(void) {
  f(0);
  printf("%d %d ", log_[0], log_[1]);
  n = 0;
  f(1);
  printf("%d\n", log_[0]);
  return 0;
}
