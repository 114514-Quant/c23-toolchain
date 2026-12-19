// FEATURES: lang.init.string-array lang.lex.string-prefix
// MODE: compile-fail
// ORACLE: any
// C23 6.7.10p16: an array of wchar_t may be initialized only by a wide string
// literal, not by an ordinary one.
#include <stddef.h>
int main(void) {
  wchar_t w[] = "ab"; /* ordinary literal into wchar_t array */
  return 0;
}
