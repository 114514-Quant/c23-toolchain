// FEATURES: libc.ctype.isupper libc.ctype.islower libc.ctype.tolower libc.ctype.toupper
// MODE: run
// EXIT: 0
#include <ctype.h>

/* C23 7.4.2.1/7.4.2.2: in the "C" locale tolower maps A-Z to a-z and toupper
 * maps a-z to A-Z; each case classifies exactly as its case implies. */
int main(void) {
  int c;
  for (c = 'A'; c <= 'Z'; c++) {
    if (!isupper(c) || islower(c)) return 1;
    if (tolower(c) != c - 'A' + 'a') return 2;
    if (toupper(c) != c) return 3;
  }
  for (c = 'a'; c <= 'z'; c++) {
    if (!islower(c) || isupper(c)) return 4;
    if (toupper(c) != c - 'a' + 'A') return 5;
    if (tolower(c) != c) return 6;
  }
  return 0;
}
