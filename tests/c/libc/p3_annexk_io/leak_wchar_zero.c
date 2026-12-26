// FEATURES: libc.wchar.swprintf_s libc.wchar.wcrtomb_s libc.wchar.wcsrtombs_s
// MODE: compile
/* K.3.1.1 (K.2p4/K.3.1.1): the Annex K interfaces are declared only when __STDC_WANT_LIB_EXT1__
   is defined as 1 before inclusion.  With no __STDC_WANT_LIB_EXT1__ definition, <wchar.h> must
   not declare any Annex K name, so a program may define its own objects with those names.
   This translation unit compiles only if no Annex K declaration leaked out of <wchar.h>. */
#define __STDC_WANT_LIB_EXT1__ 0
#include <wchar.h>

static int fwprintf_s, fwscanf_s, snwprintf_s, swprintf_s, swscanf_s;
static int vfwprintf_s, vfwscanf_s, vsnwprintf_s, vswprintf_s, vswscanf_s;
static int vwprintf_s, vwscanf_s, wprintf_s, wscanf_s;
static int wcrtomb_s, mbsrtowcs_s, wcsrtombs_s;
static int wcscat_s, wcscpy_s, wcsncat_s, wcsncpy_s;
static int wcsnlen_s, wcstok_s, wmemcpy_s, wmemmove_s;

int *const probe[] = {
  &fwprintf_s, &fwscanf_s, &snwprintf_s, &swprintf_s, &swscanf_s,
  &vfwprintf_s, &vfwscanf_s, &vsnwprintf_s, &vswprintf_s, &vswscanf_s,
  &vwprintf_s, &vwscanf_s, &wprintf_s, &wscanf_s,
  &wcrtomb_s, &mbsrtowcs_s, &wcsrtombs_s,
  &wcscat_s, &wcscpy_s, &wcsncat_s, &wcsncpy_s,
  &wcsnlen_s, &wcstok_s, &wmemcpy_s, &wmemmove_s
};

int main(void) { return probe[0] == (int *)0; }
