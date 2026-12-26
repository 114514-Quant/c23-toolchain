// FEATURES: pp.predef-date-time
// ORACLE: any
#include <stdio.h>
int main(void) {
  /* __DATE__ is "Mmm dd yyyy" (11 chars), __TIME__ is "hh:mm:ss" (8 chars) */
  if (sizeof(__DATE__) != 12) { puts("date size"); return 1; }
  if (sizeof(__TIME__) != 9) { puts("time size"); return 2; }
  if (__DATE__[3] != ' ' || __DATE__[6] != ' ') { puts("date fmt"); return 3; }
  if (__DATE__[0] < 'A' || __DATE__[0] > 'Z') { puts("date month"); return 4; }
  if (__TIME__[2] != ':' || __TIME__[5] != ':') { puts("time fmt"); return 5; }
  puts("date time ok");
  return 0;
}
