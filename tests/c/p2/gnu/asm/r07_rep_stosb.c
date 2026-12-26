// MODE: run
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
#include <string.h>
int main(void) {
  /* rep stosb fills a buffer through the D/c/a fixed registers */
  char buf[9];
  memset(buf, 0, sizeof buf);
  void *di = (void *)buf;
  long cnt = 8, al = 65;
  __asm__ volatile ("rep stosb" : "+D"(di), "+c"(cnt) : "a"(al) : "memory");
  buf[8] = 0;
  printf("%s\n", buf);
  return 0;
}
