// FEATURES: pp.predef-date-time pp.predef-file-line
// MODE: run
// ORACLE: gcc
// __DATE__/__TIME__ keep their spelling as # operands and expand to
// strings of the right shape elsewhere (gcc 13).
#include <stdio.h>
#include <string.h>
#define S(x) #x
int main(void) {
  if (strlen(__DATE__) != 11) { printf("date=%s\n", __DATE__); return 2; }
  if (strlen(__TIME__) != 8) { printf("time=%s\n", __TIME__); return 3; }
  if (strcmp(S(__DATE__), "__DATE__") != 0) return 4;
  if (strcmp(S(__TIME__), "__TIME__") != 0) return 5;
  if (strcmp(S(__FILE__), "__FILE__") != 0) return 6;
  puts("datetime ok");
  return 0;
}
