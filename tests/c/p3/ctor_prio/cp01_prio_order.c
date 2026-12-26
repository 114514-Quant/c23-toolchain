// cp01: constructor(N) priorities. A prioritised constructor goes into
// `.init_array.NNNNN` (5-digit, zero-padded); the linker sorts the numbered
// sections by N ascending and runs plain constructors last (GNU ld / lld
// rule), so the run order is 101, 150, 201, then the unprioritised one.
// FEATURES: lang.gnu.attr-ctor lang.link.init-array libc.stdio.puts
// MODE: run
#include <stdio.h>
__attribute__((constructor(201))) static void p201(void) { puts("p201"); }
__attribute__((constructor(101))) static void p101(void) { puts("p101"); }
__attribute__((constructor)) static void plain(void) { puts("plain"); }
__attribute__((constructor(150))) static void p150(void) { puts("p150"); }
int main(void) { puts("main"); return 0; }
