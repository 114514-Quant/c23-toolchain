// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// A pointer object: the cleanup gets `T **` (the address of the pointer)
// and can observe and reset the pointee through it.
#include <stdio.h>
int log_[8], n;
void closep(int **pp) { if (*pp) { log_[n++] = **pp; *pp = 0; } }
void h(void) {
  int x = 41;
  int *p __attribute__((cleanup(closep))) = &x;
  log_[n++] = 50;             /* cleanup runs after this, at block end */
}
int main(void) {
  h();
  for (int i = 0; i < n; i++) printf(i ? " %d" : "%d", log_[i]);
  printf("\n");
  return 0;
}
