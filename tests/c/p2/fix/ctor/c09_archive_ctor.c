// c09: a constructor inside an archive member.  The member is pulled in
// because main references arc_ping(); its .init_array entry must then run
// before main, like an ordinary object file's.
// FEATURES: lang.gnu.asm-basic lang.gnu.attr-ctor libc.stdio.puts
// FILES: aux/libctor.a
#include <stdio.h>
extern void arc_ping(void);
int main(void) { puts("main"); arc_ping(); return 0; }
