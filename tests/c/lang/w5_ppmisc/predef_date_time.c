// FEATURES: pp.predef-date-time
// ORACLE: any
// C23 6.10.10.1: __DATE__ is "Mmm dd yyyy" (11 chars, day space-padded) and
// __TIME__ is "hh:mm:ss" (8 chars).
#include <stdio.h>
#include <string.h>
static int isdig(char c) { return c >= '0' && c <= '9'; }
static int isalpha_(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}
int main(void) {
  const char *d = __DATE__;
  const char *t = __TIME__;
  if (strlen(d) != 11) { puts("dlen"); return 1; }
  if (!isalpha_(d[0]) || !isalpha_(d[1]) || !isalpha_(d[2])) { puts("mon"); return 2; }
  if (d[3] != ' ' || d[6] != ' ') { puts("dspace"); return 3; }
  if (!(d[4] == ' ' || isdig(d[4])) || !isdig(d[5])) { puts("day"); return 4; }
  if (!isdig(d[7]) || !isdig(d[8]) || !isdig(d[9]) || !isdig(d[10])) { puts("year"); return 5; }
  if (strlen(t) != 8) { puts("tlen"); return 6; }
  if (!isdig(t[0]) || !isdig(t[1]) || t[2] != ':') { puts("h"); return 7; }
  if (!isdig(t[3]) || !isdig(t[4]) || t[5] != ':') { puts("m"); return 8; }
  if (!isdig(t[6]) || !isdig(t[7])) { puts("s"); return 9; }
  puts("ok");
  return 0;
}
