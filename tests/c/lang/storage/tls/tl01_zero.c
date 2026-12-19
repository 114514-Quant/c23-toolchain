// FEATURES: lang.decl.thread-local
// ORACLE: none
// (the freestanding oracle runtime does not set up TLS; single-threaded _Thread_local
// behaves exactly like static storage, which the twin tests validate)
#include <stdio.h>
_Thread_local int t;
int main(void) { printf("%d\n", t); t = 3; printf("%d\n", t); return 0; }
