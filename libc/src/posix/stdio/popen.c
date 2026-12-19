/* popen.c — POSIX process pipes: popen() and pclose().
 * lean-c23 phase 2 (ELEC-522).
 *
 * Implemented directly on the raw Linux syscalls (there is no fork() in
 * phase 2): pipe(2), clone(2) with just SIGCHLD (fork semantics — the
 * child shares the address space only until it execve()s or _exit()s),
 * dup2(2) to wire the pipe end to the child's stdin/stdout, and
 * execve("/bin/sh", {"sh", "-c", command}, environ).  The parent end is
 * wrapped with fdopen(); pclose() closes the stream, wait4()s the child
 * and returns the raw wait status.
 */

#define _DEFAULT_SOURCE /* fdopen() declaration via <stdio.h> */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>
#include "../../internal/stdio_impl.h"
#include "../../internal/syscall.h"

FILE *_posix_falloc(void);
void _posix_exit_flush(void);

extern char **environ;

#ifndef SIGCHLD
#define SIGCHLD 17
#endif

#define NPOPEN_INIT 8

struct popen_ent {
	int used;
	long pid;
	FILE *f;
};

static struct popen_ent *popen_tab;
static int npopen;          /* allocated entries */

/* Grow the popen table (dynamically, so there is no fixed concurrent-popen
 * limit).  Returns 0 on success, -1 on out-of-memory. */
static int popen_tab_grow(void)
{
	int ncap = npopen != 0 ? npopen * 2 : NPOPEN_INIT;
	struct popen_ent *np = realloc(popen_tab,
			(size_t)ncap * sizeof *popen_tab);

	if (np == NULL)
		return -1;
	popen_tab = np;
	memset(&popen_tab[npopen], 0,
	       (size_t)(ncap - npopen) * sizeof *popen_tab);
	npopen = ncap;
	return 0;
}

FILE *popen(const char *command, const char *mode)
{
	int write_end;
	if (command == NULL || mode == NULL) {
		errno = EINVAL;
		return NULL;
	}
	if (strcmp(mode, "r") == 0 || strcmp(mode, "rb") == 0)
		write_end = 0;
	else if (strcmp(mode, "w") == 0 || strcmp(mode, "wb") == 0)
		write_end = 1;
	else {
		errno = EINVAL;
		return NULL;
	}

	int pfd[2];
	long r = __syscall2(SYS_pipe, (long)pfd, 0);
	if (__syscall_ret(r) < 0)
		return NULL;

	int child_end = write_end ? pfd[0] : pfd[1];
	int parent_end = write_end ? pfd[1] : pfd[0];

	long pid = __syscall2(SYS_clone, SIGCHLD, 0);
	if (__syscall_ret(pid) < 0) {
		__syscall1(SYS_close, pfd[0]);
		__syscall1(SYS_close, pfd[1]);
		return NULL;
	}

	if (pid == 0) {
		/* child: wire the pipe end to fd 0 ("r") or 1 ("w") */
		__syscall3(SYS_dup2, child_end, write_end ? 0L : 1L, 0);
		__syscall1(SYS_close, pfd[0]);
		__syscall1(SYS_close, pfd[1]);
		char *argv[] = { (char *)"sh", (char *)"-c", (char *)command,
				 NULL };
		__syscall3(SYS_execve, (long)"/bin/sh", (long)argv,
			   (long)environ);
		__syscall1(SYS_exit, 127L); /* exec failed; raw exit skips stdio flushes */
	}

	__syscall1(SYS_close, child_end);

	FILE *f = fdopen(parent_end, mode);
	if (f == NULL) {
		__syscall1(SYS_close, parent_end);
		__syscall4(SYS_wait4, pid, 0, 0, 0);
		return NULL;
	}
	for (int i = 0; ; i++) {
		if (i >= npopen) {
			if (popen_tab_grow() != 0) {
				/* out of memory: give up on tracking */
				break;
			}
			continue;
		}
		if (popen_tab[i].used)
			continue;
		popen_tab[i].used = 1;
		popen_tab[i].pid = pid;
		popen_tab[i].f = f;
		break;
	}
	return f;
}

int pclose(FILE *stream)
{
	for (int i = 0; i < npopen; i++) {
		if (!popen_tab[i].used || popen_tab[i].f != stream)
			continue;
		long pid = popen_tab[i].pid;

		popen_tab[i].used = 0;
		fclose(stream);
		long status = 0;
		long r = __syscall4(SYS_wait4, pid, (long)&status, 0, 0);
		if (__syscall_ret(r) < 0) {
			errno = ECHILD;
			return -1;
		}
		return (int)status;
	}
	errno = ECHILD;
	return -1;
}
