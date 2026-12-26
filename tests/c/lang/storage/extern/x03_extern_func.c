// FEATURES: lang.decl.storage-extern lang.decl.function-declarator
// extern on function declarations.
#include <stdio.h>
extern int triple(int);
extern int five(void);
int triple(int x) { return 3 * x; }
int main(void) { printf("%d\n", triple(4)); printf("%d\n", five()); return 0; }
int five(void) { return 5; }
