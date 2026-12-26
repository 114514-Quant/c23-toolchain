// FEATURES: lang.gnu.attr-ctor lang.link.init-array
// MODE: run
// CFLAGS: -fPIE -pie
// Constructors run in declaration order, destructors and atexit handlers in
// reverse order — the .init_array/.fini_array bounds the static PIE linker
// provides must be correct after self-relocation.
#include <stdio.h>
#include <stdlib.h>

static char order[8];
static int norder;

__attribute__((constructor)) static void ctor_a(void) { order[norder++] = 'a'; }
__attribute__((constructor)) static void ctor_b(void) { order[norder++] = 'b'; }
__attribute__((destructor)) static void dtor_z(void) { printf("dtor\n"); fflush(stdout); }
__attribute__((destructor)) static void dtor_y(void) { printf("dtor-y\n"); fflush(stdout); }
static void at_exit_fn(void) { printf("atexit\n"); }

int main(void) {
  order[norder] = 0;
  printf("ctors=%s\n", order);
  atexit(at_exit_fn);
  printf("main-end\n");
  return 0;
}
