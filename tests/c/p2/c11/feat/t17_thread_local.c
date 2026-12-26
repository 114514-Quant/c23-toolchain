// FEATURES: lang.decl.thread-local lang.std.c11-mode
// CFLAGS: -std=c11
// ORACLE: gcc
// _Thread_local gives each thread its own instance of the object; in a
// single-threaded program it behaves like static storage.
#include <stdio.h>
_Thread_local int counter = 10;
int bump(void) { counter++; return counter; }
int main(void) {
  printf("%d\n", counter);
  bump();
  bump();
  printf("%d\n", counter);
  return 0;
}

