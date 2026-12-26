// c07: _Exit() terminates immediately: destructors and atexit handlers do not
// run (C23 7.24.4.5).  The output is flushed explicitly first, because whether
// _Exit flushes stdio buffers is implementation-defined.
// FEATURES: lang.gnu.attr-ctor libc.stdlib._Exit libc.stdlib.atexit libc.stdio.fflush
// MODE: run
#include <stdio.h>
#include <stdlib.h>
__attribute__((destructor)) static void dtor(void) { puts("dtor"); }
static void ax(void) { puts("atexit"); }
int main(void) {
  atexit(ax);
  fputs("main\n", stdout);
  fflush(stdout);
  _Exit(0);
}
