// lf10: the ctor/atexit/dtor ordering must also hold in a static PIE
// (rcrt1.o self-relocation path).  REGRESSION: p3/static_pie pie03 must not
// regress.
// FEATURES: lang.gnu.attr-ctor libc.stdlib.atexit libc.stdio.puts
// MODE: run
// CFLAGS: -fPIE -pie
#include <stdio.h>
#include <stdlib.h>

static void h_ctor(void) { puts("atexit-from-ctor"); }
static void h_main(void) { puts("atexit-from-main"); }

__attribute__((constructor)) static void cplain(void)
{
	atexit(h_ctor);
}
__attribute__((destructor)) static void dplain(void) { puts("dtor"); }

int main(void)
{
	atexit(h_main);
	puts("main");
	return 0;
}
