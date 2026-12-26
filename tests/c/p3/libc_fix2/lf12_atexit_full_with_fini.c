// lf12: with a non-empty .fini_array the fini runner consumes exactly one
// atexit slot, so only 31 program registrations succeed and the 32nd fails.
// The destructors still run after all 31 handlers (reverse registration
// order).
#include <stdio.h>
#include <stdlib.h>

static int next_index = 31;

static void h(void)
{
	printf("h%d\n", next_index--);
}

__attribute__((destructor)) static void dtor(void)
{
	printf("dtor\n");
}

int main(void)
{
	int ok = 0, fail = 0;
	for (int i = 0; i < 32; i++) {
		if (atexit(h) == 0)
			ok++;
		else
			fail++;
	}
	printf("ok=%d fail=%d\n", ok, fail);
	return 0;
}
