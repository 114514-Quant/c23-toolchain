/* pwent.c — getpwuid() and getpwnam(): the /etc/passwd user database.
 * lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * Each call rescans /etc/passwd (SYS_open/SYS_read/SYS_close) for the first
 * entry whose uid or name matches. The entry is parsed into a static buffer
 * and returned through a static struct passwd, so the result stays valid
 * until the next getpwuid/getpwnam call (the POSIX non-reentrant
 * convention). A line longer than the line buffer is skipped.
 *
 * /etc/passwd format: name:passwd:uid:gid:gecos:dir:shell, one entry per
 * line, fields separated by colons; uid and gid are unsigned decimal.
 */
#include <pwd.h>
#include <stddef.h>
#include "../../internal/syscall.h"

#define _PW_LINE_MAX 4096

static char pwline[_PW_LINE_MAX];   /* the matched entry's fields */
static struct passwd pwent;         /* the returned object */

/* strcmp for the name match (kept local: string.h is a public header). */
static int str_eq(const char *a, const char *b)
{
	size_t i = 0;

	while (a[i] != '\0' && a[i] == b[i])
		i++;
	return a[i] == b[i];
}

/* Parse one /etc/passwd line (without newline) into pwent/pwline.
 * Returns 0 on success, -1 on a malformed line. */
static int pw_parse(const char *line, size_t len)
{
	char *f[7];
	size_t i, k = 0;
	unsigned long uid = 0, gid = 0;
	const char *s;

	if (len == 0 || len >= sizeof pwline)
		return -1;
	for (i = 0; i < len; i++)
		pwline[i] = line[i];
	pwline[len] = '\0';

	f[0] = pwline;
	for (i = 0; i < len; i++) {
		if (pwline[i] == ':') {
			if (k == 6)
				return -1;   /* more than 7 fields */
			pwline[i] = '\0';
			f[++k] = pwline + i + 1;
		}
	}
	if (k != 6)          /* need exactly 7 fields */
		return -1;

	/* uid and gid: unsigned decimal, digits only */
	for (s = f[2]; *s >= '0' && *s <= '9'; s++)
		uid = uid * 10 + (unsigned long)(*s - '0');
	if (*s != '\0' || s == f[2])
		return -1;
	for (s = f[3]; *s >= '0' && *s <= '9'; s++)
		gid = gid * 10 + (unsigned long)(*s - '0');
	if (*s != '\0' || s == f[3])
		return -1;

	pwent.pw_name   = f[0];
	pwent.pw_passwd = f[1];
	pwent.pw_uid    = (uid_t)uid;
	pwent.pw_gid    = (gid_t)gid;
	pwent.pw_gecos  = f[4];
	pwent.pw_dir    = f[5];
	pwent.pw_shell  = f[6];
	return 0;
}

/* Does the entry parsed last match the request? */
static int pw_match_p(int by_uid, unsigned long uid, const char *name)
{
	if (by_uid)
		return (unsigned long)pwent.pw_uid == uid;
	return name[0] == pwent.pw_name[0] && str_eq(name, pwent.pw_name);
}

/* Scan /etc/passwd; match by uid (by_uid != 0) or by name. */
static struct passwd *pw_scan(int by_uid, unsigned long uid,
                              const char *name)
{
	int fd;
	char buf[2048];
	char line[_PW_LINE_MAX];
	size_t len = 0;      /* current line length in line[] */
	int skip = 0;        /* set while a line overflows line[] */
	int found = 0;
	long n;

	fd = (int)__syscall_ret(__syscall3(SYS_open, (long)"/etc/passwd", 0 /* O_RDONLY */, 0));
	if (fd < 0)
		return 0;

	while (!found && (n = __syscall_ret(__syscall3(SYS_read, fd, (long)buf,
	                               (long)sizeof buf))) > 0) {
		for (size_t i = 0; i < (size_t)n && !found; i++) {
			if (buf[i] == '\n') {
				if (!skip && pw_parse(line, len) == 0
				    && pw_match_p(by_uid, uid, name))
					found = 1;
				len = 0;
				skip = 0;
			} else if (!skip) {
				if (len + 1 < sizeof line)
					line[len++] = buf[i];
				else
					skip = 1;   /* line too long: drop it */
			}
		}
	}
	/* a last line without trailing newline */
	if (!found && !skip && len > 0 && pw_parse(line, len) == 0
	    && pw_match_p(by_uid, uid, name))
		found = 1;

	__syscall_ret(__syscall1(SYS_close, fd));
	return found ? &pwent : 0;
}

struct passwd *getpwuid(uid_t uid)
{
	return pw_scan(1, (unsigned long)uid, "");
}

struct passwd *getpwnam(const char *name)
{
	if (name == 0)
		return 0;
	return pw_scan(0, 0, name);
}
