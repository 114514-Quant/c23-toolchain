// lf09: atexit registered by a constructor in another translation unit.
// The fini runner is registered before ANY constructor runs, so the handler
// from the aux TU's constructor still runs before the destructors, in
// reverse registration order.
// gcc + glibc prints: ctor-aux / main / atexit-main / atexit-aux-ctor /
// dtor-aux / dtor-main
// FEATURES: lang.decl.linkage-multi-tu lang.gnu.attr-ctor libc.stdlib.atexit
// MODE: run
// FILES: aux/lf_aux.c
#include <stdio.h>
#include <stdlib.h>

static void h_main(void) { puts("atexit-main"); }

__attribute__((destructor)) static void dtor_main(void) { puts("dtor-main"); }

int main(void)
{
	atexit(h_main);
	puts("main");
	return 0;
}
