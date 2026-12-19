// c10: a non-static (externally visible) constructor in another TU runs
// alongside the main TU's static one; both link without duplicate-symbol
// errors even though the aux TU also defines an ordinary extern helper.
// FEATURES: lang.gnu.attr-ctor lang.decl.linkage-multi-tu libc.stdio.puts
// FILES: aux/xu.c
#include <stdio.h>
__attribute__((constructor)) static void mctor(void) { puts("mctor"); }
__attribute__((destructor)) static void mdtor(void) { puts("mdtor"); }
int main(void) { puts("main"); return 0; }
