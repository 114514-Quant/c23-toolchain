// c03: constructor priorities. A .init_array.N section carries the priority N;
// the linker sorts the numbered sections by N ascending and runs plain
// constructors last (GNU ld / lld rule).  The C attribute form
// `constructor(N)` is accepted but the priority is not modelled by the code
// generator, so the priority sections are written by hand here.
// FEATURES: lang.gnu.attr-ctor lang.gnu.attribute lang.gnu.asm-basic libc.stdio.puts
// MODE: run
#include <stdio.h>
void p101(void) { puts("p101"); }
void p150(void) { puts("p150"); }
void p201(void) { puts("p201"); }
__asm__ (
  ".section .init_array.00101,\"aw\",@init_array\n"
  ".align 8\n"
  ".quad p101\n"
  ".section .init_array.00150,\"aw\",@init_array\n"
  ".align 8\n"
  ".quad p150\n"
  ".section .init_array.00201,\"aw\",@init_array\n"
  ".align 8\n"
  ".quad p201\n"
  ".text\n"
);
__attribute__((constructor)) static void plain(void) { puts("plain"); }
int main(void) { puts("main"); return 0; }
