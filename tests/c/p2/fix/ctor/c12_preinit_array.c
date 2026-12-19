// c12: .preinit_array runs before every .init_array entry (the linker merges
// the preinit entries in front of the init region; the libc start code has no
// separate preinit walker).
// FEATURES: libc.stdio.puts
// FILES: aux/preinit.s
#include <stdio.h>
extern void preinit_fn(void);
__attribute__((constructor)) static void cctor(void) { puts("cctor"); }
int main(void) { puts("main"); return 0; }
