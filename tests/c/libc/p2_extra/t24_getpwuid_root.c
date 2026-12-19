// FEATURES: libc.pwd.getpwuid libc.pwd.struct_passwd
// getpwuid(0) returns the root entry of /etc/passwd: name "root", uid 0,
// gid 0, with nonempty home directory and shell.
#include <pwd.h>
#include <string.h>

int main(void) {
	struct passwd *pw = getpwuid(0);
	if (pw == 0) return 1;
	if (pw->pw_name == 0 || strcmp(pw->pw_name, "root") != 0) return 2;
	if (pw->pw_uid != 0) return 3;
	if (pw->pw_gid != 0) return 4;
	if (pw->pw_dir == 0 || pw->pw_dir[0] == '\0') return 5;
	if (pw->pw_shell == 0 || pw->pw_shell[0] == '\0') return 6;
	if (pw->pw_passwd == 0) return 7;
	if (pw->pw_gecos == 0) return 8;
	return 0;
}
