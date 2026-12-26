// v12: volatile sig_atomic_t is the type signal handlers must use; reads and
// writes of it are volatile accesses of the underlying integer type.  The
// oracle printf subset has no <signal.h>, so the typedef is spelled out (it is
// an int on every supported ABI).
// FEATURES: lang.type.qualifiers lang.decl.typedef libc.stdio.printf
// MODE: run
#include <stdio.h>
typedef int sig_atomic_t;
volatile sig_atomic_t flag;
int main(void) {
  flag = 0;
  flag = 1;
  int a = flag;
  flag = 2;
  int b = flag;
  printf("%d %d\n", a, b);
  return 0;
}
