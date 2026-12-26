// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// Several cleaned objects of one scope run in reverse declaration order.
#include <stdio.h>

int log_[8], n;
void note(int *p) { log_[n++] = *p; }

void h(void) {
  int a __attribute__((cleanup(note))) = 1;
  int b __attribute__((cleanup(note))) = 2;
  int c __attribute__((cleanup(note))) = 3;
}

int main(void) {
  h();                        /* cleans c, then b, then a */
  for (int i = 0; i < n; i++) printf(i ? " %d" : "%d", log_[i]);
  printf("\n");
  return 0;
}
