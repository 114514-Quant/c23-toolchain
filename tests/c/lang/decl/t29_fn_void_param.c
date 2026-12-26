// FEATURES: lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static int five(void) { return 5; }
int main(void) { printf("%d\n", five()); return 0; }
