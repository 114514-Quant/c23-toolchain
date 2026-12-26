// cp05: atexit interleaving. atexit handlers run in reverse registration
// order and all of them run before the .fini_array destructors; destructor
// priorities order the fini_array itself (unprioritised first, then
// descending priority).
// FEATURES: lang.gnu.attr-ctor libc.stdlib.atexit libc.stdio.puts
// MODE: run
#include <stdio.h>
#include <stdlib.h>
static void h1(void) { puts("atexit-1"); }
static void h2(void) { puts("atexit-2"); }
__attribute__((constructor(101))) static void c101(void) { puts("ctor-101"); }
__attribute__((destructor(101))) static void d101(void) { puts("dtor-101"); }
__attribute__((destructor)) static void dplain(void) { puts("dtor-plain"); }
__attribute__((destructor(150))) static void d150(void) { puts("dtor-150"); }
int main(void) {
  puts("main");
  atexit(h1);
  atexit(h2);
  return 0;
}
