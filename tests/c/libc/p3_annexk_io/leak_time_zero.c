// FEATURES: libc.time.asctime_s libc.time.ctime_s libc.time.gmtime_s libc.time.localtime_s
// MODE: compile
/* K.3.8.1 (K.2p4/K.3.1.1): the Annex K time conversion functions are declared only when
   __STDC_WANT_LIB_EXT1__ is defined as 1 before inclusion.  With no __STDC_WANT_LIB_EXT1__
   definition, <time.h> must not declare any Annex K name, so a program may define its own
   objects with those names.
   This translation unit compiles only if no Annex K declaration leaked out of <time.h>. */
#define __STDC_WANT_LIB_EXT1__ 0
#include <time.h>

static int asctime_s, ctime_s, gmtime_s, localtime_s;

int *const probes[] = { &asctime_s, &ctime_s, &gmtime_s, &localtime_s };

int main(void) { return probes[0] == (int *)0; }
