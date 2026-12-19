// FEATURES: lang.init.static-address lang.init.string-array
#include <stdio.h>
static const char *msgs[] = {"err", "ok", "warn"};
static const char *const *pick = &msgs[1];
int main(void) {
  const char *m = *pick;
  printf("%s %s\n", m, msgs[2]);
  printf("%d %d\n", msgs[0][0] == 'e', msgs[2][0] == 'w');
  printf("%s\n", msgs[0] + 1);
  printf("%c%c\n", msgs[2][0], msgs[2][3]);
  return 0;
}
