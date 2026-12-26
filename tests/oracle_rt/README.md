# oracle_rt — minimal runtime for validating language tests with Lean's bundled clang

LOCKED (Leader-owned). Used only by `scripts/validate_tests.py --oracle clang` to check that the
expected outputs of `tests/c/lang/**`, `tests/c/neg/**`, `tests/c/programs/**` are right, on machines
without gcc. It is NOT part of the toolchain.

Language tests may only use this subset of the library (enforced by `scripts/lint_tests.py`):

* headers: `<stddef.h> <stdint.h> <limits.h> <stdbool.h> <stdarg.h> <stdalign.h> <stdnoreturn.h>
  <iso646.h> <float.h> <stdio.h> <stdlib.h> <string.h>`
* `printf sprintf snprintf puts putchar` with conversions `%d %i %u %x %X %o %c %s %p %%`, length
  modifiers `hh h l ll z t j`, flags `- + space 0 #`, width and precision (incl. `*`).
  **No floating conversions** (`%f %e %g %a`): print floating values via integer conversion or comparisons.
* `malloc calloc realloc free exit abort abs labs llabs atoi`
* `memcpy memmove memset memcmp strlen strcmp strncmp strcpy strncpy strcat strchr strrchr strstr`
