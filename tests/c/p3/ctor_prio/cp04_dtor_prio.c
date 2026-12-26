// cp04: destructor priorities. The .fini_array is walked backward: the linker
// places the numbered .fini_array.NNNNN sections ascending (101, 150, 201) and
// the plain .fini_array last, so destructors run unprioritised first, then
// descending by priority (201, 150, 101).
// FEATURES: lang.gnu.attr-ctor lang.link.init-array libc.stdio.puts
// MODE: run
#include <stdio.h>
__attribute__((destructor(101))) static void d101(void) { puts("d101"); }
__attribute__((destructor(201))) static void d201(void) { puts("d201"); }
__attribute__((destructor)) static void dplain(void) { puts("dplain"); }
__attribute__((destructor(150))) static void d150(void) { puts("d150"); }
int main(void) { puts("main"); return 0; }
