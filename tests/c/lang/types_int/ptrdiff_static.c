// FEATURES: lang.type.int-sizes
// MODE: compile
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
_Static_assert(sizeof(ptrdiff_t) == sizeof(void *), "");
_Static_assert(sizeof(size_t) == sizeof(void *), "");
_Static_assert((ptrdiff_t)-1 == -1, "");
_Static_assert((size_t)-1 == SIZE_MAX, "");
_Static_assert(SIZE_MAX == UINT64_MAX, "");
_Static_assert(PTRDIFF_MAX == INT64_MAX, "");

int main(void) { return 0; }
