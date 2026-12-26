/* realpath.c — POSIX canonical pathname resolution. lean-c23 phase 2
 * (ELEC-522).
 *
 * Resolves path to an absolute canonical form: '.' and '..' components are
 * processed textually and every component is checked for existence; a
 * component that readlink(2) resolves is spliced in (up to 40 levels, then
 * ELOOP).  When resolved is NULL the result is placed in a malloc'd
 * PATH_MAX buffer the caller must free.
 */

#define _DEFAULT_SOURCE
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "../../internal/syscall.h"

#define PATH_MAX 4096
#define MAXSYMLINKS 40

static int path_exists(const char *p)
{
	long r = __syscall3(SYS_access, (long)p, 0 /* F_OK */, 0);
	return r == 0;
}

char *realpath(const char *restrict path, char *restrict resolved)
{
	if (path == NULL) {
		errno = EINVAL;
		return NULL;
	}
	if (path[0] == '\0') {
		errno = ENOENT;
		return NULL;
	}

	char *out = resolved;
	if (out == NULL) {
		out = malloc(PATH_MAX);
		if (out == NULL) {
			errno = ENOMEM;
			return NULL;
		}
	}

	/* work: the remaining path to process, always starting with '/'.
	 * other: ping-pong buffer for symlink splicing. */
	char wa[PATH_MAX + 1], wb[PATH_MAX + 1], lnk[PATH_MAX + 1];
	char *work = wa, *other = wb;

	if (path[0] == '/') {
		strcpy(work, path);
	} else {
		long r = __syscall3(SYS_getcwd, (long)work, PATH_MAX, 0);
		if (r < 0) {
			if (resolved == NULL)
				free(out);
			return NULL; /* errno set by __syscall_ret */
		}
		size_t l = strlen(work);
		if (l + 1 + strlen(path) + 1 > PATH_MAX) {
			errno = ENAMETOOLONG;
			goto fail;
		}
		work[l] = '/';
		strcpy(work + l + 1, path);
	}

	out[0] = '\0';
	int links = 0;

	while (*work != '\0') {
		while (*work == '/')
			work++;
		if (*work == '\0')
			break;

		char *comp = work;
		while (*work != '\0' && *work != '/')
			work++;
		size_t cl = (size_t)(work - comp);
		char after = *work; /* '/' or NUL */
		*work = '\0';

		if (cl == 1 && comp[0] == '.') {
			/* "." — skip */
		} else if (cl == 2 && comp[0] == '.' && comp[1] == '.') {
			/* ".." — drop the last component of out; a leading
			 * ".." at the root is ignored, as POSIX requires. */
			char *slash = strrchr(out, '/');
			if (slash == NULL)
				; /* out is "" — nothing to pop yet */
			else if (slash == out)
				out[1] = '\0';
			else
				*slash = '\0';
		} else {
			size_t ol = strlen(out);
			int root = (ol == 1 && out[0] == '/');
			if (ol + (root ? 0 : 1) + cl + 1 > PATH_MAX) {
				errno = ENAMETOOLONG;
				goto fail;
			}
			if (ol == 0) {
				out[0] = '/';
				strcpy(out + 1, comp);
			} else if (root) {
				strcpy(out + 1, comp);
			} else {
				out[ol] = '/';
				strcpy(out + ol + 1, comp);
			}

			/* symlink? */
			long n = __syscall4(SYS_readlink, (long)out,
					    (long)lnk, PATH_MAX, 0);
			if (n >= 0) {
				if (++links > MAXSYMLINKS) {
					errno = ELOOP;
					goto fail;
				}
				lnk[n] = '\0';
				const char *rest =
					(after == '/') ? work + 1 : "";
				if (lnk[0] == '/') {
					/* absolute target: restart at root */
					out[0] = '\0';
					if ((size_t)n + 1 + strlen(rest) + 1 >
					    PATH_MAX) {
						errno = ENAMETOOLONG;
						goto fail;
					}
					strcpy(other, lnk);
					if (rest[0] != '\0') {
						strcat(other, "/");
						strcat(other, rest);
					}
				} else {
					/* relative target: drop the symlink
					 * component we just appended */
					char *slash = strrchr(out, '/');
					if (slash == out)
						out[1] = '\0';
					else
						*slash = '\0';
					if ((size_t)n + 1 + strlen(rest) + 1 >
					    PATH_MAX) {
						errno = ENAMETOOLONG;
						goto fail;
					}
					strcpy(other, lnk);
					if (rest[0] != '\0') {
						strcat(other, "/");
						strcat(other, rest);
					}
				}
				char *tmp = work;
				work = other;
				other = tmp;
				continue;
			}

			/* regular component: must exist */
			if (!path_exists(out)) {
				/* errno set by the failed access */
				if (errno == 0)
					errno = ENOENT;
				goto fail;
			}
		}

		if (after != '\0')
			work++; /* skip the '/' we overwrote */
	}

	/* out is "" only if the path resolved to nothing — impossible for a
	 * non-empty input; make it the root. */
	if (out[0] == '\0') {
		out[0] = '/';
		out[1] = '\0';
	}
	return out;

fail:
	if (resolved == NULL)
		free(out);
	return NULL;
}
