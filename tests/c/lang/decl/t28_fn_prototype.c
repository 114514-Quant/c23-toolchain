// FEATURES: lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static int add(int, int);
static int add(int a, int b) { return a + b; }
int main(void) { printf("%d\n", add(40, 2)); return 0; }
