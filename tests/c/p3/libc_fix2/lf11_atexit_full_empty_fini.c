// lf11: with an empty .fini_array (no destructors anywhere) the startup
// code must not consume an atexit slot for the fini runner, so a program can
// still register the full table of 32 handlers (_C23_ATEXIT_MAX); the 33rd
// registration fails and returns non-zero.
#include <stdio.h>
#include <stdlib.h>

static int next_index = 32;

static void h(void)
{
	printf("h%d\n", next_index--);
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
	int rc33 = atexit(h);
	printf("ok=%d fail=%d rc33_nonzero=%d\n", ok, fail, rc33 != 0);
	return 0;
}
