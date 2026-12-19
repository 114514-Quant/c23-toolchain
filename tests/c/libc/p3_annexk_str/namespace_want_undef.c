// FEATURES: libc.string.memcpy_s libc.wchar.wcscpy_s
// ORACLE: gcc
/* 7.26.1/6: without __STDC_WANT_LIB_EXT1__ the Annex K names stay available for user code */
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>

/* None of these names may leak from any header when __STDC_WANT_LIB_EXT1__ is
   not defined as 1: define local objects with the same names. */
static int memcpy_s, memmove_s, strcpy_s, strncpy_s, strcat_s, strncat_s;
static int strtok_s, strerror_s, strerrorlen_s, strnlen_s, memset_s;
static int wcscpy_s, wcsncpy_s, wcscat_s, wcsncat_s, wcstok_s;
static int wmemcpy_s, wmemmove_s, wcsnlen_s;
static int getenv_s, bsearch_s;
static int set_constraint_handler_s, abort_handler_s, ignore_handler_s;
typedef char errno_t;
typedef float rsize_t;
static int RSIZE_MAX;

int main(void)
{
	return memcpy_s + RSIZE_MAX;
}
