// FEATURES: lang.type.int-sizes
// MODE: compile
#include <stddef.h>
#include <stdint.h>

/* LP64: char 1, short 2, int 4, long 8, long long 8, pointer 8 */
_Static_assert(sizeof(char) == 1, "char");
_Static_assert(sizeof(short) == 2, "short");
_Static_assert(sizeof(int) == 4, "int");
_Static_assert(sizeof(long) == 8, "long");
_Static_assert(sizeof(long long) == 8, "long long");
_Static_assert(sizeof(void *) == 8, "pointer");
_Static_assert(sizeof(char *) == 8, "char pointer");
_Static_assert(sizeof(size_t) == 8, "size_t");
_Static_assert(sizeof(ptrdiff_t) == 8, "ptrdiff_t");
_Static_assert(sizeof(intmax_t) == 8, "intmax_t");
_Static_assert(sizeof(unsigned long) == 8, "unsigned long");
_Static_assert(sizeof(signed long) == 8, "signed long");

int main(void) { return 0; }
