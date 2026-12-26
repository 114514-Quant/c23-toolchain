// auxiliary TU: a constructor that registers an atexit handler, plus a
// destructor, both in a TU other than the one holding main.
#include <stdio.h>
#include <stdlib.h>

static void h_aux(void) { puts("atexit-aux-ctor"); }

__attribute__((constructor)) static void caux(void)
{
	puts("ctor-aux");
	atexit(h_aux);
}
__attribute__((destructor)) static void daux(void) { puts("dtor-aux"); }
