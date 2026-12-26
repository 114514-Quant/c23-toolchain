// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// A loop-body object is cleaned at the end of EVERY iteration, in all
// three loop forms -- including the iteration a `break` leaves from.
#include <stdio.h>
int log_[16], n;
void note(int *p) { log_[n++] = *p; }
int main(void) {
  for (int i = 0; i < 3; i++) {
    int b __attribute__((cleanup(note))) = i;
  }
  int i = 0;
  while (i < 2) {
    int w __attribute__((cleanup(note))) = 10 + i;
    i++;
  }
  i = 0;
  do {
    int d __attribute__((cleanup(note))) = 20 + i;
    i++;
  } while (i < 2);
  for (int k = 0; k < 2; k++) {
    int f __attribute__((cleanup(note))) = 30 + k;
    if (k == 1) break;        /* f (31) cleaned by the break */
  }
  for (int i = 0; i < n; i++) printf(i ? " %d" : "%d", log_[i]);
  printf("\n");
  return 0;
}
