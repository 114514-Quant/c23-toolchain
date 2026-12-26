// cp07: priorities under static PIE (-fPIE -pie). The prioritised
// .init_array.NNNNN / .fini_array.NNNNN sections must be collected and ordered
// correctly after self-relocation, exactly as for static non-PIE.
// FEATURES: lang.gnu.attr-ctor lang.link.init-array libc.stdio.puts
// MODE: run
// CFLAGS: -fPIE -pie
#include <stdio.h>
__attribute__((constructor(101))) static void c101(void) { puts("c101"); }
__attribute__((constructor(102))) static void c102(void) { puts("c102"); }
__attribute__((constructor)) static void cplain(void) { puts("cplain"); }
__attribute__((destructor(101))) static void d101(void) { puts("d101"); }
__attribute__((destructor)) static void dplain(void) { puts("dplain"); }
int main(void) { puts("main"); return 0; }
