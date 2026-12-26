// c11: .fini_array.N priority sections.  The linker sorts the fini array by
// priority ascending with plain entries last, and the libc walks the fini
// array backwards, so execution order is: plain, 201, 150, 101.
// FEATURES: lang.gnu.asm-basic lang.gnu.attr-ctor libc.stdio.puts
#include <stdio.h>
static void f101(void) { puts("f101"); }
static void f150(void) { puts("f150"); }
static void f201(void) { puts("f201"); }
__asm__(".section .fini_array.00101,\"aw\",@fini_array\n.quad f101");
__asm__(".section .fini_array.00150,\"aw\",@fini_array\n.quad f150");
__asm__(".section .fini_array.00201,\"aw\",@fini_array\n.quad f201");
__asm__(".section .fini_array,\"aw\",@fini_array\n.quad fplain");
static void fplain(void) { puts("fplain"); }
int main(void) { puts("main"); return 0; }
