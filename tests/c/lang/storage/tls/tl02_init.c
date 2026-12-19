// FEATURES: lang.decl.thread-local
// ORACLE: none
#include <stdio.h>
_Thread_local int t = 42;
int get(void) { return t; }
int main(void) { printf("%d\n", t); t += 1; printf("%d\n", get()); return 0; }
