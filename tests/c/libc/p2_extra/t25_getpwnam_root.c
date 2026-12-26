// FEATURES: libc.pwd.getpwnam libc.pwd.getpwuid libc.pwd.struct_passwd
// getpwnam("root") and getpwuid(0) describe the same account; unknown
// names and uids return NULL.
#include <pwd.h>
#include <string.h>

int main(void) {
	struct passwd *byname, *byuid;
	if (getpwnam("no_such_user_4xyz") != 0) return 1;
	if (getpwuid(424242424) != 0) return 2;
	if (getpwnam("") != 0) return 3;
	byname = getpwnam("root");
	if (byname == 0) return 4;
	if (byname->pw_uid != 0) return 5;
	byuid = getpwuid(0);
	if (byuid == 0) return 6;
	if (strcmp(byname->pw_name, byuid->pw_name) != 0) return 7;
	if (byname->pw_gid != byuid->pw_gid) return 8;
	return 0;
}
