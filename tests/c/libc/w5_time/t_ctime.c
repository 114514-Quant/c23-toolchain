// FEATURES: libc.time.ctime libc.time.asctime
// MODE: run
#include <stdio.h>
#include <time.h>

/* C23 7.27.3.4: ctime(t) == asctime(localtime(t)); UTC here. */
int main(void) {
  time_t t;
  t = 0;      fputs(ctime(&t), stdout);
  t = -1;     fputs(ctime(&t), stdout);
  t = 951782400; fputs(ctime(&t), stdout);
  return 0;
}
