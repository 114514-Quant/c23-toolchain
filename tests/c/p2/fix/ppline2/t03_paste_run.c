// FEATURES: pp.func-macro pp.predef-file-line
// MODE: run
// ORACLE: gcc
// __LINE__ pasted through an indirect invocation: the argument is
// pre-expanded to the line number first, so the paste yields w9 (line 9).
#include <stdio.h>
#define CAT(a,b) a##b
#define XCAT(a,b) CAT(a,b)
int XCAT(w,__LINE__) = 5;
int main(void) {
  if (w9 != 5) { printf("w9=%d\n", w9); return 1; }
  puts("paste run ok");
  return 0;
}
