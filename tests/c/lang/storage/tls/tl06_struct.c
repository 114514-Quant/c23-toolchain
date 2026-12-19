// FEATURES: lang.decl.thread-local
// ORACLE: none
#include <stdio.h>
struct P { int x; int y; };
_Thread_local struct P p = {4, 9};
int main(void) { printf("%d %d\n", p.x, p.y); return 0; }
