// lf07: atexit handlers registered by constructors must run BEFORE the
// .fini_array destructors, because the fini runner is registered before the
// constructors run (glibc/gcc order).  gcc + glibc prints
//   ctor / ctor101 / main / atexit-main / atexit-plain-ctor / atexit-101-ctor
//   / dtor / dtor101
// (constructors run by ascending priority, unprioritised last; atexit
// handlers in reverse registration order, then the destructors)
// (atexit handlers in reverse registration order, then the destructors).
// REGRESSION: p2/fix/ctor c05 and p3/ctor_prio cp05 must not regress.
// FEATURES: lang.gnu.attr-ctor libc.stdlib.atexit libc.stdio.puts
#include <stdio.h>
#include <stdlib.h>

static void h_main(void) { puts("atexit-main"); }
static void h_ctor(void) { puts("atexit-plain-ctor"); }
static void h_ctor101(void) { puts("atexit-101-ctor"); }

__attribute__((constructor)) static void cplain(void)
{
	puts("ctor");
	atexit(h_ctor);
}
__attribute__((constructor(101))) static void c101(void)
{
	puts("ctor101");
	atexit(h_ctor101);
}
__attribute__((destructor)) static void dplain(void) { puts("dtor"); }
__attribute__((destructor(101))) static void d101(void) { puts("dtor101"); }

int main(void)
{
	atexit(h_main);
	puts("main");
	return 0;
}
