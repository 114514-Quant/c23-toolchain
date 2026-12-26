// c06: exit() runs the destructors just like returning from main.
// FEATURES: lang.gnu.attr-ctor libc.stdlib.exit libc.stdio.puts
// MODE: run
// EXIT: 3
#include <stdio.h>
#include <stdlib.h>
__attribute__((destructor)) static void dtor(void) { puts("dtor"); }
int main(void) { puts("main"); exit(3); }
