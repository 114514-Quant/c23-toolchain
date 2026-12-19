// c08: hand-written .s object using GOTPCREL / PLT relocations, registered as
// a constructor through a .init_array entry in the same object.  Exercises the
// relocation types that must keep working (ELEC-586) alongside the new
// constructor-array support.
// FEATURES: lang.gnu.asm-basic libc.stdio.puts lang.gnu.attr-ctor
// FILES: aux/relocs.s
#include <stdio.h>
extern void sctor(void);
__attribute__((constructor)) static void cctor(void) { puts("cctor"); }
int main(void) { puts("main"); return 0; }
