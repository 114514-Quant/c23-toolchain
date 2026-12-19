/* env_posix.c — POSIX environment manipulation: setenv(), unsetenv(),
 * putenv().  lean-c23 phase 2 (ELEC-522).
 *
 * environ/getenv live in libc/src/process/env.c (read-only for this file).
 * On the first manipulation call the original environ array is copied into
 * a private, growable array with a parallel "owned" flag per entry (owned
 * entries were malloc'd here and are freed on replace/remove); environ is
 * then repointed at the private array so getenv() sees every change.
 */

#define _DEFAULT_SOURCE /* getenv()/setenv() family declarations via <stdlib.h> */

#include <stdlib.h>
#include <string.h>
#include <errno.h>

extern char **environ;

static char **env_arr;
static unsigned char *env_own;
static size_t env_cap; /* allocated slots in env_arr/env_own */
static int env_ready;

static int env_init(void)
{
	if (env_ready)
		return 0;

	size_t n = 0;
	while (environ != NULL && environ[n] != NULL)
		n++;

	env_cap = n + 17;
	env_arr = malloc(env_cap * sizeof *env_arr);
	env_own = calloc(env_cap, sizeof *env_own);
	if (env_arr == NULL || env_own == NULL) {
		free(env_arr);
		free(env_own);
		env_arr = NULL;
		env_own = NULL;
		errno = ENOMEM;
		return -1;
	}
	for (size_t i = 0; i < n; i++)
		env_arr[i] = environ[i];
	env_arr[n] = NULL;
	environ = env_arr;
	env_ready = 1;
	return 0;
}

static int env_grow(void)
{
	size_t n = 0;
	while (env_arr[n] != NULL)
		n++;
	if (n + 1 < env_cap)
		return 0;

	size_t ncap = env_cap * 2;
	char **na = realloc(env_arr, ncap * sizeof *na);
	if (na == NULL) {
		errno = ENOMEM;
		return -1;
	}
	env_arr = na;
	unsigned char *no = realloc(env_own, ncap * sizeof *no);
	if (no == NULL) {
		env_arr = realloc(env_arr, env_cap * sizeof *env_arr);
		errno = ENOMEM;
		return -1;
	}
	env_own = no;
	for (size_t i = n + 1; i < env_cap; i++)
		env_own[i] = 0;
	env_cap = ncap;
	return 0;
}

/* Find the entry "name=..." (name of exactly len bytes); -1 if absent. */
static int env_find(const char *name, size_t len)
{
	for (int i = 0; env_arr[i] != NULL; i++)
		if (strncmp(env_arr[i], name, len) == 0 &&
		    env_arr[i][len] == '=')
			return i;
	return -1;
}

int setenv(const char *name, const char *value, int overwrite)
{
	if (name == NULL || *name == '\0' || strchr(name, '=') != NULL) {
		errno = EINVAL;
		return -1;
	}
	if (env_init() != 0)
		return -1;

	size_t len = strlen(name);
	int i = env_find(name, len);
	if (i >= 0 && !overwrite)
		return 0;

	size_t vlen = value != NULL ? strlen(value) : 0;
	char *e = malloc(len + vlen + 2);
	if (e == NULL) {
		errno = ENOMEM;
		return -1;
	}
	memcpy(e, name, len);
	e[len] = '=';
	if (vlen != 0)
		memcpy(e + len + 1, value, vlen);
	e[len + 1 + vlen] = '\0';

	if (i >= 0) {
		if (env_own[i])
			free(env_arr[i]);
		env_arr[i] = e;
		env_own[i] = 1;
		return 0;
	}
	if (env_grow() != 0) {
		free(e);
		return -1;
	}
	int n = 0;
	while (env_arr[n] != NULL)
		n++;
	env_arr[n] = e;
	env_own[n] = 1;
	env_arr[n + 1] = NULL;
	return 0;
}

int unsetenv(const char *name)
{
	if (name == NULL || *name == '\0' || strchr(name, '=') != NULL) {
		errno = EINVAL;
		return -1;
	}
	if (env_init() != 0)
		return -1;

	int i = env_find(name, strlen(name));
	if (i < 0)
		return 0;
	if (env_own[i])
		free(env_arr[i]);
	for (int j = i; env_arr[j] != NULL; j++) {
		env_arr[j] = env_arr[j + 1];
		env_own[j] = env_own[j + 1];
	}
	return 0;
}

int putenv(char *string)
{
	if (string == NULL) {
		errno = EINVAL;
		return -1;
	}
	if (env_init() != 0)
		return -1;
	if (strchr(string, '=') == NULL) {
		/* glibc semantics: a string without '=' removes the name
		 * (and its value) from the environment and succeeds. */
		size_t len = strlen(string);
		int i;
		while ((i = env_find(string, len)) >= 0) {
			if (env_own[i])
				free(env_arr[i]);
			for (int j = i; env_arr[j] != NULL; j++) {
				env_arr[j] = env_arr[j + 1];
				env_own[j] = env_own[j + 1];
			}
		}
		return 0;
	}

	size_t len = (size_t)((const char *)strchr(string, '=') - string);
	int i = env_find(string, len);
	if (i >= 0) {
		if (env_own[i])
			free(env_arr[i]);
		env_arr[i] = string;
		env_own[i] = 0; /* caller owns it now */
		return 0;
	}
	if (env_grow() != 0)
		return -1;
	int n = 0;
	while (env_arr[n] != NULL)
		n++;
	env_arr[n] = string;
	env_own[n] = 0;
	env_arr[n + 1] = NULL;
	return 0;
}
