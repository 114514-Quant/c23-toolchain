// FEATURES: lang.expr.call lang.prog.smoke
// MODE: run
// CFLAGS: -fPIC
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
int main(void) {
  char buf[16];
  strcpy(buf, "pic");
  printf("%s %zu\n", buf, strlen(buf));
  int *p = malloc(sizeof(int) * 4);
  for (int i = 0; i < 4; i++) p[i] = i + 1;
  int s = 0;
  for (int i = 0; i < 4; i++) s += p[i];
  printf("%d\n", s);
  free(p);
  puts("done");
  return 0;
}
