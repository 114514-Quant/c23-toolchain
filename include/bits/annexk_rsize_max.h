/* bits/annexk_rsize_max.h -- RSIZE_MAX (C23 K.3.4): the largest size the bounds-checking interfaces accept.
   A size greater than RSIZE_MAX (for example a negative value converted to size_t) is a runtime-constraint
   violation. */
#ifndef RSIZE_MAX
#define RSIZE_MAX (0xffffffffffffffffUL >> 1)
#endif
