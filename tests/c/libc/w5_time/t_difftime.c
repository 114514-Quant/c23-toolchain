// FEATURES: libc.time.difftime
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <time.h>

/* C23 7.27.2.2: difftime(t1, t0) computes t1 - t0 as a double. */
int main(void) {
  printf("%lld\n", (long long)difftime(0, 0));
  printf("%lld\n", (long long)difftime(100, 50));
  printf("%lld\n", (long long)difftime(50, 100));
  printf("%lld\n", (long long)difftime(-1, 0));
  printf("%lld\n", (long long)difftime(0, -1));
  printf("%lld\n", (long long)difftime(4102444800, 946684800));
  printf("%lld\n", (long long)difftime(946684800, 4102444800));
  printf("%lld\n", (long long)difftime(2147483647, -2147483648));
  return 0;
}
