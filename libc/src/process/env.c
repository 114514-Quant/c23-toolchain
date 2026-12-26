/* env.c — communication with the environment: environ, getenv().
 * lean-c23 W2-LIBC-START.
 *
 * environ is initialized by __libc_start_main (start.c) from the process
 * environment block. getenv() matches "name=value" entries of the "C" locale
 * environment. system() is NOT defined here: the real implementation lives
 * in libc/src/posix/proc/system.c (/bin/sh -c via fork/execve/wait4). The
 * phase-1 stub that used to sit in this file made any program that calls
 * both getenv and system fail to link with "multiple definition of
 * `system'" (PH2-FIX-LIBC-SMALL).
 */
#include <stdlib.h>

extern char **environ;

char *getenv(const char *name)
{
	size_t len;

	if (name == 0 || environ == 0)
		return 0;
	for (len = 0; name[len] != '\0'; len++)
		;
	if (len == 0)
		return 0;
	for (char **e = environ; *e != 0; e++) {
		const char *entry = *e;
		size_t i = 0;

		while (entry[i] == name[i]) {
			if (entry[i] == '\0')
				break;
			i++;
		}
		if (i == len && entry[i] == '=')
			return (char *)entry + len + 1;
	}
	return 0;
}
