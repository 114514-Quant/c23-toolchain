// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// Nested blocks: inner objects are cleaned before outer ones, and each
// cleanup has run by the time control reaches the next statement.
#include <stdio.h>

int log_[8], n;
void note(int *p) { log_[n++] = *p; }

void h(void) {
  int a __attribute__((cleanup(note))) = 1;
  {
    int b __attribute__((cleanup(note))) = 2;
    {
      int c __attribute__((cleanup(note))) = 3;
    }
    log_[n++] = 50;           /* c cleaned */
  }
  log_[n++] = 60;             /* b cleaned */
}

int main(void) {
  h();                        /* cleans c, b, then 50 60 logged, a last */
  for (int i = 0; i < n; i++) printf(i ? " %d" : "%d", log_[i]);
  printf("\n");
  return 0;
}
