// FEATURES: libc.locale.setlocale
// EXIT: 0
// MODE: run
#include <locale.h>

/* C23 7.11.1.1: 1000000 is not one of the six LC_* category values
   (nor LC_ALL); the selection cannot be performed and returns NULL. */
int main(void) {
  if (setlocale(1000000, "C") != 0) return 1;
  return 0;
}
