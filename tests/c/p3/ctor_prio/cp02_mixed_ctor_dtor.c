// cp02: mixed prioritised / unprioritised constructors and destructors.
// Constructors: prioritised ones ascending (101, 150), then unprioritised ones
// in declaration order.  Destructors run in the reverse of the constructor
// order: unprioritised destructors first (reverse declaration order), then
// prioritised ones descending (150, 101) — the .fini_array is walked backward.
// FEATURES: lang.gnu.attr-ctor lang.link.init-array libc.stdio.puts
// MODE: run
#include <stdio.h>
__attribute__((constructor)) static void ctor_a(void) { puts("ctor-a"); }
__attribute__((constructor(150))) static void ctor_150(void) { puts("ctor-150"); }
__attribute__((constructor)) static void ctor_b(void) { puts("ctor-b"); }
__attribute__((constructor(101))) static void ctor_101(void) { puts("ctor-101"); }
__attribute__((destructor)) static void dtor_a(void) { puts("dtor-a"); }
__attribute__((destructor(150))) static void dtor_150(void) { puts("dtor-150"); }
__attribute__((destructor)) static void dtor_b(void) { puts("dtor-b"); }
__attribute__((destructor(101))) static void dtor_101(void) { puts("dtor-101"); }
int main(void) { puts("main"); return 0; }
