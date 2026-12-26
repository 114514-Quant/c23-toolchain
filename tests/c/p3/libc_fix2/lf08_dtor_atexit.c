// lf08: atexit registered from inside a destructor.  exit() processes the
// handler list as a flat loop that keeps taking the newest entry, so a
// handler registered while the fini runner runs is executed right after the
// destructor that registered it, before the remaining destructors.
// gcc + glibc prints: main / atexit-main / dtorB / dtorA / atexit-from-dtor
// (fini_array runs in reverse order: B first, then A registers the handler).
// FEATURES: lang.gnu.attr-ctor libc.stdlib.atexit libc.stdio.puts
#include <stdio.h>
#include <stdlib.h>

static void h_main(void) { puts("atexit-main"); }
static void h_dtor(void) { puts("atexit-from-dtor"); }

__attribute__((destructor)) static void dtorA(void)
{
	puts("dtorA");
	atexit(h_dtor);
}
__attribute__((destructor)) static void dtorB(void) { puts("dtorB"); }

int main(void)
{
	atexit(h_main);
	puts("main");
	return 0;
}
