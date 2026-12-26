// c05: atexit handlers registered by main run before destructors: the libc
// start code registers the .fini_array walker with atexit before main is
// called, and atexit handlers run in reverse registration order (glibc rule).
// FEATURES: lang.gnu.attr-ctor libc.stdlib.atexit libc.stdio.puts
// MODE: run
#include <stdio.h>
#include <stdlib.h>
__attribute__((constructor)) static void ctor(void) { puts("ctor"); }
__attribute__((destructor)) static void dtor(void) { puts("dtor"); }
static void h(void) { puts("atexit"); }
int main(void) { puts("main"); atexit(h); return 0; }
