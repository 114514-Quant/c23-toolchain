/* <string.h> - C23 string handling (ISO/IEC 9899:2024, section 7.26).
 *
 * Specification header of the lean-c23 C library. Freestanding-friendly:
 * defines size_t and NULL itself so the header compiles standalone with
 * -nostdinc (the freestanding <stddef.h> may not be present yet).  The
 * typedef/macro are identical to the ones <stddef.h> provides, so both
 * headers may be included in any order (C11+ allows identical typedef
 * redefinition).
 */

#ifndef _STRING_H
#define _STRING_H

/* 7.19 Common definitions: size_t and NULL */
#ifndef _C23_SIZE_T_DEFINED
#define _C23_SIZE_T_DEFINED
typedef unsigned long size_t;
#endif

#ifndef NULL
#define NULL ((void *)0)
#endif

/* 7.26.1 String manipulation functions */
void *memcpy(void *restrict s1, const void *restrict s2, size_t n);
void *memccpy(void *restrict s1, const void *restrict s2, int c, size_t n);
void *memmove(void *s1, const void *s2, size_t n);
char *strcpy(char *restrict s1, const char *restrict s2);
char *strncpy(char *restrict s1, const char *restrict s2, size_t n);
char *strdup(const char *s);
char *strndup(const char *s, size_t n);
char *strcat(char *restrict s1, const char *restrict s2);
char *strncat(char *restrict s1, const char *restrict s2, size_t n);
size_t strxfrm(char *restrict s1, const char *restrict s2, size_t n);

/* 7.26.2 String comparison functions */
int memcmp(const void *s1, const void *s2, size_t n);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
int strcoll(const char *s1, const char *s2);

/* 7.26.3 Search functions */
void *memchr(const void *s, int c, size_t n);
char *strchr(const char *s, int c);
size_t strcspn(const char *s1, const char *s2);
char *strpbrk(const char *s1, const char *s2);
char *strrchr(const char *s, int c);
size_t strspn(const char *s1, const char *s2);
char *strstr(const char *s1, const char *s2);
char *strtok(char *restrict s1, const char *restrict s2);

/* 7.26.6 Miscellaneous functions */
void *memset(void *s, int c, size_t n);
void *memset_explicit(void *s, int c, size_t n);
char *strerror(int errnum);
size_t strlen(const char *s);

/* Phase 2 (ELEC-500): POSIX/GNU extensions, hidden in strict ISO modes (docs/PHASE2.md). */
#include <bits/features.h>
#if __C23_POSIX_VISIBLE
#include <bits/posix_string.h>
#endif

#if defined(__STDC_WANT_LIB_EXT1__) && __STDC_WANT_LIB_EXT1__ == 1   /* C23 Annex K */
#include <bits/annexk_errno_t.h>
#include <bits/annexk_rsize_t.h>
#include <bits/annexk_string.h>
#endif

#endif /* _STRING_H */
