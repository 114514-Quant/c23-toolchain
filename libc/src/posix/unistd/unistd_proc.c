#define _DEFAULT_SOURCE 1
/* unistd_proc.c — POSIX process identity, creation, execution and system
 * configuration on raw Linux system calls.
 * lean-c23 phase 2 (ELEC-500), task PH2-POSIX-UNISTD.
 *
 * vfork/exec: vfork is the real SYS_vfork (the child shares the parent's
 * address space and the parent stays suspended until the child execs or exits
 * — the child must only call exec* or _exit), and the exec family is
 * SYS_execve plus the PATH-searching wrappers.  fork itself lives in
 * libc/src/posix/proc/fork.c (task PH2-POSIX-PROC) so that system() and the
 * wait family share one definition.
 */
#include <unistd.h>
#include <errno.h>
#include <stddef.h>
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <limits.h>
#include <time.h>
#include "../../internal/syscall.h"

void _exit(int status)
{
	__syscall1(SYS_exit_group, status);
	for (;;)
		__syscall1(SYS_exit, status);
}

pid_t getpid(void)
{
	return (pid_t)__syscall0(SYS_getpid);
}

pid_t getppid(void)
{
	return (pid_t)__syscall0(SYS_getppid);
}

uid_t getuid(void)
{
	return (uid_t)__syscall0(SYS_getuid);
}

uid_t geteuid(void)
{
	return (uid_t)__syscall0(SYS_geteuid);
}

gid_t getgid(void)
{
	return (gid_t)__syscall0(SYS_getgid);
}

gid_t getegid(void)
{
	return (gid_t)__syscall0(SYS_getegid);
}

int setuid(uid_t uid)
{
	return (int)__syscall_ret(__syscall1(SYS_setuid, uid));
}

int setgid(gid_t gid)
{
	return (int)__syscall_ret(__syscall1(SYS_setgid, gid));
}

pid_t setsid(void)
{
	return (pid_t)__syscall_ret(__syscall0(SYS_setsid));
}

pid_t getsid(pid_t pid)
{
	return (pid_t)__syscall_ret(__syscall1(SYS_getsid, pid));
}

pid_t getpgrp(void)
{
	return (pid_t)__syscall0(SYS_getpgrp);
}

int setpgid(pid_t pid, pid_t pgid)
{
	return (int)__syscall_ret(__syscall2(SYS_setpgid, pid, pgid));
}

pid_t getpgid(pid_t pid)
{
	return (pid_t)__syscall_ret(__syscall1(SYS_getpgid, pid));
}

/* fork is defined in libc/src/posix/proc/fork.c (PH2-POSIX-PROC); defining it
 * here as well would be a duplicate symbol when both objects are linked. */

pid_t vfork(void)
{
	/* SYS_vfork (CLONE_VM|CLONE_VFORK) shares this stack with the child, so
	 * any call the child makes between vfork() and exec/_exit clobbers the
	 * suspended parent's stack-resumption slots and the parent resumes into
	 * garbage.  clone(CLONE_VFORK|SIGCHLD) without CLONE_VM gives a COW fork
	 * whose parent still stays suspended until the child execs or exits --
	 * the observable POSIX vfork contract (POSIX 2008 defines vfork's child
	 * as restricted to exec/_exit only, so memory sharing is not observable
	 * by conforming programs). */
	return (pid_t)__syscall_ret(__syscall5(SYS_clone,
	    (long)(0x4000 /* CLONE_VFORK */ | 17 /* SIGCHLD */), 0, 0, 0, 0));
}

int execve(const char *path, char *const argv[], char *const envp[])
{
	return __syscall_ret(__syscall3(SYS_execve, (long)path, (long)argv, (long)envp));
}

int execv(const char *path, char *const argv[])
{
	return execve(path, argv, environ);
}

/* Search the directories of PATH (taken from envp when given, else from
 * environ) for an executable `file'.  A `file' containing a slash is executed
 * directly.  ENOENT/ENOTDIR keep the search going, EACCES is remembered, and
 * ENOEXEC falls back to /bin/sh (POSIX). */
static int execvpe_search(const char *file, char *const argv[], char *const envp[])
{
	char *path = 0;
	char cand[PATH_MAX + 1];
	const char *p, *q;
	size_t flen;
	int acc = 0;

	if (strchr(file, '/') != 0)
		return execve(file, argv, envp);

	if (envp != 0) {
		for (char *const *e = envp; *e != 0; e++)
			if (strncmp(*e, "PATH=", 5) == 0) {
				path = (char *)(*e + 5);
				break;
			}
	}
	if (path == 0)
		path = getenv("PATH");
	if (path == 0)
		path = "/bin:/usr/bin";

	p = path;
	flen = strlen(file);
	for (;;) {
		size_t dlen;
		size_t total;

		q = strchr(p, ':');
		dlen = (q != 0) ? (size_t)(q - p) : strlen(p);
		/* an empty directory component means the current directory */
		if (dlen == 0) {
			p = ".";
			dlen = 1;
		}
		total = dlen + 1 + flen + 1;
		if (total <= sizeof cand) {
			memcpy(cand, p, dlen);
			cand[dlen] = '/';
			memcpy(cand + dlen + 1, file, strlen(file) + 1);
			execve(cand, argv, envp);
			if (errno == EACCES)
				acc = 1;
			if (errno != ENOENT && errno != ENOTDIR)
				return -1;   /* EACCES, ENOEXEC, ...: stop here */
		}
		if (q == 0)
			break;
		p = q + 1;
	}
	errno = acc ? EACCES : ENOENT;
	return -1;
}

int execvp(const char *file, char *const argv[])
{
	return execvpe_search(file, argv, environ);
}

int execvpe(const char *file, char *const argv[], char *const envp[])
{
	return execvpe_search(file, argv, envp);
}

#define EXECL_MAX 64

int execl(const char *path, const char *arg, ...)
{
	char *argv[EXECL_MAX];
	va_list ap;
	const char *a;
	int n = 0;

	va_start(ap, arg);
	for (a = arg; a != 0; a = va_arg(ap, const char *)) {
		if (n >= EXECL_MAX - 1) {
			va_end(ap);
			errno = E2BIG;
			return -1;
		}
		argv[n++] = (char *)a;
	}
	va_end(ap);
	argv[n] = 0;
	return execve(path, argv, environ);
}

int execle(const char *path, const char *arg, ...)
{
	char *argv[EXECL_MAX];
	va_list ap;
	const char *a;
	char *const *envp;
	int n = 0;

	va_start(ap, arg);
	for (a = arg; a != 0; a = va_arg(ap, char *)) {
		if (n >= EXECL_MAX - 1) {
			va_end(ap);
			errno = E2BIG;
			return -1;
		}
		argv[n++] = (char *)a;
	}
	envp = va_arg(ap, char *const *);
	va_end(ap);
	argv[n] = 0;
	return execve(path, argv, envp);
}

int execlp(const char *file, const char *arg, ...)
{
	char *argv[EXECL_MAX];
	va_list ap;
	const char *a;
	int n = 0;

	va_start(ap, arg);
	for (a = arg; a != 0; a = va_arg(ap, const char *)) {
		if (n >= EXECL_MAX - 1) {
			va_end(ap);
			errno = E2BIG;
			return -1;
		}
		argv[n++] = (char *)a;
	}
	va_end(ap);
	argv[n] = 0;
	return execvp(file, argv);
}

long syscall(long number, ...)
{
	va_list ap;
	long a, b, c, d, e, f;

	va_start(ap, number);
	a = va_arg(ap, long);
	b = va_arg(ap, long);
	c = va_arg(ap, long);
	d = va_arg(ap, long);
	e = va_arg(ap, long);
	f = va_arg(ap, long);
	va_end(ap);
	return __syscall6(number, a, b, c, d, e, f);
}

unsigned int sleep(unsigned int seconds)
{
	struct timespec req, rem;

	req.tv_sec = (long)seconds;
	req.tv_nsec = 0;
	rem.tv_sec = 0;
	rem.tv_nsec = 0;
	if (__syscall_ret(__syscall2(SYS_nanosleep, (long)&req, (long)&rem)) < 0) {
		/* interrupted: glibc returns the unslept time */
		if (errno != EINTR)
			return seconds;
		return (unsigned int)rem.tv_sec;
	}
	return 0;
}

int usleep(useconds_t usec)
{
	struct timespec req, rem;

	req.tv_sec = (long)(usec / 1000000u);
	req.tv_nsec = (long)(usec % 1000000u) * 1000L;
	rem.tv_sec = 0;
	rem.tv_nsec = 0;
	while (__syscall2(SYS_nanosleep, (long)&req, (long)&rem) < 0) {
		if (errno != EINTR)
			return -1;
		req = rem;
	}
	return 0;
}

unsigned int alarm(unsigned int seconds)
{
	return (unsigned int)__syscall1(SYS_alarm, seconds);
}

int isatty(int fd)
{
	/* TCGETS (0x5401) succeeds only on a terminal; the kernel writes the
	 * termios structure through the third argument, so a real buffer is
	 * needed even though we discard it. */
	char buf[64];

	if (__syscall_ret(__syscall3(SYS_ioctl, fd, 0x5401L, (long)buf)) < 0)
		return 0;
	return 1;
}

int pause(void)
{
	return (int)__syscall_ret(__syscall0(SYS_pause));
}

int getpagesize(void)
{
	return 4096;
}

/* Kernel utsname: six NUL-terminated fields of 65 bytes, nodename is the
 * second one. */
int gethostname(char *name, size_t len)
{
	struct {
		char sysname[65];
		char nodename[65];
		char release[65];
		char version[65];
		char machine[65];
		char domainname[65];
	} uts;
	size_t i;
	long r;

	if (name == 0 || len == 0) {
		errno = EINVAL;
		return -1;
	}
	r = __syscall1(SYS_uname, (long)&uts);
	if (r < 0) {
		errno = -r;
		return -1;
	}
	for (i = 0; i + 1 < len && uts.nodename[i] != '\0'; i++)
		name[i] = uts.nodename[i];
	name[i] = '\0';
	if (uts.nodename[i] != '\0') {
		errno = ENAMETOOLONG;
		return -1;
	}
	return 0;
}

int ttyname_r(int fd, char *buf, size_t buflen)
{
	char path[32];
	char tmp[64];
	const char dec[] = "0123456789";
	char digits[16];
	ssize_t n;
	int v, nd, i;

	/* TCGETS (0x5401) succeeds only on a terminal. */
	{
		char tbuf[64];
		if (__syscall_ret(__syscall3(SYS_ioctl, fd, 0x5401L, (long)tbuf)) < 0)
			return errno;
	}
	/* The terminal's device path is /proc/self/fd/<fd>. */
	if (fd < 0)
		return EBADF;
	v = fd;
	nd = 0;
	do {
		digits[nd++] = dec[v % 10];
		v /= 10;
	} while (v != 0);
	path[0] = '/'; path[1] = 'p'; path[2] = 'r'; path[3] = 'o'; path[4] = 'c';
	path[5] = '/'; path[6] = 's'; path[7] = 'e'; path[8] = 'l'; path[9] = 'f';
	path[10] = '/'; path[11] = 'f'; path[12] = 'd'; path[13] = '/';
	for (i = 0; i < nd; i++)
		path[14 + i] = digits[nd - 1 - i];
	path[14 + nd] = '\0';
	n = __syscall_ret(__syscall4(SYS_readlinkat, -100 /* AT_FDCWD */, (long)path,
				    (long)tmp, sizeof tmp - 1));
	if (n < 0)
		return errno;
	if ((size_t)n >= buflen)
		return ENAMETOOLONG;
	for (i = 0; i < n; i++)
		buf[i] = tmp[i];
	buf[n] = '\0';
	return 0;
}

char *ttyname(int fd)
{
	static char name[64];

	if (ttyname_r(fd, name, sizeof name) != 0)
		return 0;
	return name;
}

long sysconf(int name)
{
	switch (name) {
	case _SC_ARG_MAX: {
		struct { unsigned long cur, max; } rl;

		/* glibc: argv+envp is capped at RLIMIT_STACK/4, with the
		 * POSIX floor of _POSIX_ARG_MAX (131072). */
		if (__syscall_ret(__syscall2(SYS_getrlimit,
					     3 /* RLIMIT_STACK */,
					     (long)&rl)) < 0)
			return 131072;
		if (rl.cur == 0 || rl.cur > (unsigned long)LONG_MAX)
			return 131072;      /* RLIM_INFINITY or unknown */
		{
			unsigned long v = rl.cur / 4;

			return (long)(v < 131072 ? 131072 : v);
		}
	}
	case _SC_CHILD_MAX: {
		struct { unsigned long cur, max; } rl;

		if (__syscall_ret(__syscall2(SYS_getrlimit,
					     6 /* RLIMIT_NPROC */,
					     (long)&rl)) < 0)
			return -1;
		if (rl.cur > (unsigned long)LONG_MAX)
			return LONG_MAX;    /* RLIM_INFINITY: no limit */
		return (long)rl.cur;
	}
	case _SC_CLK_TCK:
		return 100;         /* USER_HZ of the x86-64 kernel ABI */
	case _SC_NPROCESSORS_CONF:
	case _SC_NPROCESSORS_ONLN: {
		/* sched_getaffinity returns the number of bytes copied. */
		unsigned long mask[16];   /* up to 1024 CPUs */
		long n = __syscall3(SYS_sched_getaffinity, 0, sizeof mask, (long)mask);
		long cnt = 0;

		if (n < 0) {
			errno = -n;
			return -1;
		}
		for (long i = 0; i < n && i < (long)sizeof mask; i++) {
			unsigned long b = ((unsigned char *)mask)[i];
			while (b != 0) {
				b &= b - 1;
				cnt++;
			}
		}
		return cnt;
	}
	case _SC_OPEN_MAX: {
		struct { unsigned long cur, max; } rl;

		if (__syscall_ret(__syscall2(SYS_getrlimit, 7 /* RLIMIT_NOFILE */,
					     (long)&rl)) < 0)
			return -1;
		if (rl.cur > (unsigned long)LONG_MAX)
			return LONG_MAX;
		return (long)rl.cur;
	}
	case _SC_PAGESIZE:
		return 4096;
	case _SC_NGROUPS_MAX:
		return 65536;
	case _SC_JOB_CONTROL:
		return 1;
	case _SC_SAVED_IDS:
		return 1;
	case _SC_VERSION:
		return _POSIX_VERSION;
	case _SC_PHYS_PAGES:
	case _SC_AVPHYS_PAGES: {
		struct {
			long uptime;
			unsigned long loads[3];
			unsigned long totalram;
			unsigned long freeram;
			unsigned long sharedram;
			unsigned long bufferram;
			unsigned long totalswap;
			unsigned long freeswap;
			unsigned short procs;
			unsigned short pad;
			unsigned long totalhigh;
			unsigned long freehigh;
			unsigned int mem_unit;
		} si;

		long r = __syscall1(SYS_sysinfo, (long)&si);
		if (r < 0) {
			errno = -r;
			return -1;
		}
		if (si.mem_unit == 0)
			si.mem_unit = 1;
		if (name == _SC_PHYS_PAGES)
			return (long)(si.totalram * si.mem_unit / 4096);
		return (long)(si.freeram * si.mem_unit / 4096);
	}
	default:
		errno = EINVAL;
		return -1;
	}
}
