// FEATURES: libc.pwd.getpwuid libc.pwd.getpwnam
// The returned struct passwd and its strings stay valid until the next
// call; a later call for the same key returns the same name again.
#include <pwd.h>
#include <string.h>

int main(void) {
	char saved[256];
	struct passwd *a, *b;
	a = getpwuid(0);
	if (a == 0) return 1;
	if (strlen(a->pw_name) >= sizeof saved) return 2;
	strcpy(saved, a->pw_name);
	b = getpwnam("root");       /* may overwrite the static storage */
	if (b == 0) return 3;
	a = getpwuid(0);            /* re-fetch: same account again */
	if (a == 0) return 4;
	if (strcmp(a->pw_name, saved) != 0) return 5;
	if (a->pw_uid != 0) return 6;
	return 0;
}
