// FEATURES: lang.expr.string-literal-obj
// MODE: run
// 6.2.4p3 - a string literal has static storage duration; a pointer to it
// remains valid for the whole program
#include <stdio.h>
const char *pick(void) { return "ok"; }
int main(void) {
  const char *s = pick();
  puts(s);
  return (s[0] == 'o' && s[1] == 'k' && s[2] == '\0') ? 0 : 1;
}
