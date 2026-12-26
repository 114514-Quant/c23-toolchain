// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// The cleanup function receives the address of the object whatever its
// type: here a struct, and the cleanup reads a member through it.
#include <stdio.h>
struct S { int v; };
int log_[8], n;
void snote(struct S *p) { log_[n++] = p->v; }
int main(void) {
  {
    struct S s __attribute__((cleanup(snote)));
    s.v = 33;
  }
  log_[n++] = 50;
  for (int i = 0; i < n; i++) printf(i ? " %d" : "%d", log_[i]);
  printf("\n");
  return 0;
}
