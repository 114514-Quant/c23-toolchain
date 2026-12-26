// FEATURES: libc.stdio.sscanf
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a = 0;
  unsigned u = 0;
  double d = 0.0;
  char s[16] = {0};
  char c = 0;
  /* one call mixing every common conversion */
  if (sscanf("42 0x2a 3.5 word ! 99", "%d %x %lf %s %c %d",
             &a, &u, &d, s, &c, &a) != 6) return 1;
  if (a != 99) return 2;
  if (u != 42u) return 3;
  if (d != 3.5) return 4;
  if (s[0] != 'w' || s[1] != 'o' || s[2] != 'r' || s[3] != 'd' || s[4] != 0) return 5;
  if (c != '!') return 6;
  return 0;
}
