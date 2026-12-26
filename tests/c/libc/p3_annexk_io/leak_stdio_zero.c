// FEATURES: libc.stdio.fopen_s libc.stdio.fprintf_s libc.stdio.tmpnam_s
// MODE: compile
/* K.3.1.1 (K.2p4/K.3.1.1): the Annex K interfaces are declared only when __STDC_WANT_LIB_EXT1__
   is defined as 1 before inclusion.  With no __STDC_WANT_LIB_EXT1__ definition, <stdio.h> must
   not declare any Annex K name, so a program may define its own objects with those names.
   This translation unit compiles only if no Annex K declaration leaked out of <stdio.h>. */
#define __STDC_WANT_LIB_EXT1__ 0
#include <stdio.h>

static int fopen_s, freopen_s, tmpfile_s, tmpnam_s;
static int fprintf_s, printf_s, scanf_s;
static int snprintf_s, sprintf_s, sscanf_s, gets_s;
static int vfprintf_s, vfscanf_s, vprintf_s, vscanf_s;
static int vsscanf_s, vsnprintf_s, vsprintf_s;

int *const probe[] = {
  &fopen_s, &freopen_s, &tmpfile_s, &tmpnam_s,
  &fprintf_s, &printf_s, &scanf_s,
  &snprintf_s, &sprintf_s, &sscanf_s, &gets_s,
  &vfprintf_s, &vfscanf_s, &vprintf_s, &vscanf_s,
  &vsprintf_s
};

int main(void) { return probe[0] == (int *)0; }
