// FEATURES: lang.lex.string-concat lang.init.string-array
// ORACLE: any
#include <stdio.h>
char s[] = "ab" "cd" "ef";
int main(void) {
  printf("%d %d %s\n", (int)sizeof s, s[2], s);
  return 0;
}
