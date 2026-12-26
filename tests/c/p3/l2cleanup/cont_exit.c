// FEATURES: lang.gnu.attribute
// MODE: run
// ORACLE: gcc
// `continue` cleans the current iteration's object before the next
// iteration starts.
#include <stdio.h>
int log_[8], n;
void note(int *p) { log_[n++] = *p; }
int main(void) {
  for (int i = 0; i < 4; i++) {
    int b __attribute__((cleanup(note))) = i;
    if (i % 2) continue;
    log_[n++] = 100 + i;
  }
  for (int i = 0; i < n; i++) printf(i ? " %d" : "%d", log_[i]);
  printf("\n");
  return 0;
}
