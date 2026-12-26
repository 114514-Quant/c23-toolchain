// cp06: one function used as both constructor and destructor with the same
// priority — the two attribute lists are independent, so the function is
// entered once before main and once at exit.
// FEATURES: lang.gnu.attribute lang.gnu.attr-ctor lang.link.init-array libc.stdio.puts
// MODE: run
#include <stdio.h>
__attribute__((constructor(101), destructor(101))) static void both(void) {
  puts("both");
}
__attribute__((constructor)) static void plain_ctor(void) { puts("plain-ctor"); }
__attribute__((destructor)) static void plain_dtor(void) { puts("plain-dtor"); }
int main(void) { puts("main"); return 0; }
