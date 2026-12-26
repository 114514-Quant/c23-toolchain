// c04: destructors run in reverse registration order at exit (glibc walks
// .fini_array backward; the linker emits the merged array reversed so the
// libc's forward walker matches).
// FEATURES: lang.gnu.attr-ctor libc.stdio.puts
// MODE: run
#include <stdio.h>
__attribute__((destructor)) static void d1(void) { puts("d1"); }
__attribute__((destructor)) static void d2(void) { puts("d2"); }
__attribute__((destructor)) static void d3(void) { puts("d3"); }
int main(void) { puts("main"); return 0; }
