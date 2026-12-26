// FEATURES: lang.decl.thread-local lang.thread.tls lang.thread.tls-init lang.expr.addr-deref
// MODE: run
// CFLAGS: -fPIE -pie
// Static PIE TLS, main thread: the initial TLS image (including a TLS
// initializer that holds an address of a normal global, which the linker must
// emit as a R_X86_64_RELATIVE relocation applied by rcrt1.o) is found through
// the PT_TLS p_vaddr plus the load base.
#include <stdio.h>

int g_val = 42;
_Thread_local int t_val = 7;
_Thread_local int *t_ptr = &g_val;   /* TLS initializer holding an address */
_Thread_local static int t_own = 11;

int main(void) {
  if (t_val != 7 || t_ptr != &g_val) return 3;
  if (t_own != 11) return 4;
  t_val += 2;
  printf("tls=%d tptr=%d own=%d\n", t_val, t_ptr == &g_val, t_own);
  return 0;
}
