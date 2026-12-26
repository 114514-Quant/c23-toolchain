// FEATURES: libc.stdlib.qsort_s libc.stdlib.getenv_s libc.stdlib.wcstombs_s
// MODE: compile
/* K.3.6.1.1-K.3.6.1.3 (K.2p4/K.3.1.1): the Annex K interfaces, including the constraint
   handlers, are declared only when __STDC_WANT_LIB_EXT1__ is defined as 1 before inclusion.
   With no __STDC_WANT_LIB_EXT1__ definition, <stdlib.h> must not declare any Annex K name,
   so a program may define its own objects with those names.
   This translation unit compiles only if no Annex K declaration leaked out of <stdlib.h>. */
#define __STDC_WANT_LIB_EXT1__ 0
#include <stdlib.h>

static int abort_handler_s, ignore_handler_s, set_constraint_handler_s;
static int bsearch_s, qsort_s, getenv_s;
static int mbstowcs_s, wcstombs_s, wctomb_s;

int *const probes[] = {
  &abort_handler_s, &ignore_handler_s, &set_constraint_handler_s,
  &bsearch_s, &qsort_s, &getenv_s,
  &mbstowcs_s, &wcstombs_s, &wctomb_s
};

int main(void) { return probes[0] == (int *)0; }
