// c01: a constructor runs before main and a destructor at exit (PH2-FIX-CTOR).
// Before the fix the linker treated .init_array as read-only data and dropped
// it, and crt1's weak __init_array_start/end stubs shadowed the linker's
// definitions, so constructors never ran at all.
// FEATURES: lang.gnu.attr-ctor lang.gnu.attribute lang.decl.storage-static libc.stdio.printf libc.stdio.puts
// MODE: run
#include <stdio.h>
static int x;
__attribute__((constructor)) static void init(void) { x = 42; }
__attribute__((destructor)) static int fini(void) { puts("fini"); return 0; }
int main(void) {
  printf("x=%d\n", x);
  return 0;
}
