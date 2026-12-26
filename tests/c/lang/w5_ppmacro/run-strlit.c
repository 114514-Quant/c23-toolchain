// FEATURES: pp.stringize
// MODE: run
// EXIT: 0
// Stringized punctuator spellings are usable as strings at runtime.
#include <stdio.h>
#include <string.h>
#define S(x) #x
int main(void) {
  printf("%s %s %s\n", S(->), S(<<=), S(...));
  return strcmp(S(->), "->") == 0 ? 0 : 1;
}
