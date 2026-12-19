/* pwd.h — POSIX §9.2.2 user database access (getpwuid/getpwnam).
 * lean-c23 phase 2 (ELEC-500, task PH2-POSIX-EXTRA).
 *
 * The user database is /etc/passwd, parsed line by line
 * (libc/src/posix/extra/pwent.c): name:passwd:uid:gid:gecos:dir:shell.
 * getpwuid/getpwnam return a pointer to a static struct passwd whose string
 * members point into a static buffer that is overwritten by the next call
 * (the POSIX non-reentrant convention); they return NULL when no entry
 * matches or the database cannot be read.
 */
#ifndef _C23_PWD_H
#define _C23_PWD_H

#ifdef __cplusplus
extern "C" {
#endif

/* size_t and NULL, defined here so the header is self-contained
 * (-nostdinc). Duplicate identical typedefs/macro definitions across
 * headers are valid C. */
#ifndef _C23_SIZE_T_DEFINED
#define _C23_SIZE_T_DEFINED
typedef unsigned long size_t;
#endif
#ifndef _C23_NULL_DEFINED
#define _C23_NULL_DEFINED
#define NULL ((void *)0)
#endif

/* User and group ids (kernel __kernel_uid32_t: unsigned int). */
#ifndef _UID_T_DEFINED
#define _UID_T_DEFINED
typedef unsigned int uid_t;
#endif
#ifndef _GID_T_DEFINED
#define _GID_T_DEFINED
typedef unsigned int gid_t;
#endif

struct passwd {
	char *pw_name;    /* user name */
	char *pw_passwd;  /* encrypted password (usually "x": shadow) */
	uid_t pw_uid;     /* user id */
	gid_t pw_gid;     /* group id */
	char *pw_gecos;   /* real name / comment field */
	char *pw_dir;     /* home directory */
	char *pw_shell;   /* shell program */
};

struct passwd *getpwuid(uid_t uid);
struct passwd *getpwnam(const char *name);

#endif /* !_C23_PWD_H */
