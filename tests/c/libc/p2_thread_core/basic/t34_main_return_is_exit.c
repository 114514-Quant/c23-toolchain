// FEATURES: libc.stdlib.atexit libc.stdio.printf
// Returning from main is a normal process exit: the return value becomes
// the exit status and atexit handlers still run.
// EXIT: 7
#include <stdio.h>
#include <stdlib.h>

static void bye(void) { printf("atexit ran\n"); }

int main(void) {
	atexit(bye);
	return 7;
}
