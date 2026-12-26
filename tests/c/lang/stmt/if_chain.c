// FEATURES: lang.stmt.if
// MODE: run
#include <stdio.h>
static const char *grade(int s) {
  if (s >= 90)
    return "A";
  else if (s >= 80)
    return "B";
  else if (s >= 70)
    return "C";
  else if (s >= 60)
    return "D";
  else
    return "F";
}
int main(void) {
  printf("%s %s %s %s %s\n", grade(95), grade(85), grade(75), grade(60), grade(0));
  return 0;
}
