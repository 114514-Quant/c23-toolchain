// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// EXIT: 0
// MODE: run
#include <locale.h>

/* C23 7.11.1.1: if the selection cannot be performed, setlocale returns
   a null pointer; the current locale is left unchanged. */
int main(void) {
  if (setlocale(LC_ALL, "zz_NO_SUCH_LOCALE_zz") != 0) return 1;
  return 0;
}
