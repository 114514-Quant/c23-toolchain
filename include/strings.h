/* <strings.h> — BSD/POSIX case-insensitive and legacy string operations.
 *
 * The historical BSD interface kept separate from <string.h> by POSIX:
 * strcasecmp/strncasecmp (case-insensitive comparison), the legacy
 * bzero/bcmp/bcopy trio, index/rindex (pre-strchr spelling) and ffs.
 *
 * Specification header of the lean-c23 C library; self-contained like the
 * other headers (defines size_t itself so it compiles standalone with
 * -nostdinc; identical typedef redefinition is allowed, C11+).
 */

#ifndef _STRINGS_H
#define _STRINGS_H

#include <bits/features.h>
#if __C23_POSIX_VISIBLE

#ifndef _C23_SIZE_T_DEFINED
#define _C23_SIZE_T_DEFINED
typedef unsigned long size_t;
#endif

/* strcasecmp()/strncasecmp(): strcmp()/strncmp() ignoring case (ASCII). */
int strcasecmp(const char *s1, const char *s2);
int strncasecmp(const char *s1, const char *s2, size_t n);

/* bzero(): zero n bytes at s (deprecated by memset). */
void bzero(void *s, size_t n);

/* bcmp(): memcmp() spelling (deprecated). */
int bcmp(const void *s1, const void *s2, size_t n);

/* bcopy(): memmove() spelling — handles overlapping regions (deprecated). */
void bcopy(const void *src, void *dst, size_t n);

/* index()/rindex(): strchr()/strrchr() spelling (deprecated). */
char *index(const char *s, int c);
char *rindex(const char *s, int c);

/* ffs(): find the first (least significant) set bit, numbering bits from
 * 1; returns 0 when x is 0. */
int ffs(int x);

#endif /* __C23_POSIX_VISIBLE */
#endif /* _STRINGS_H */
