// FEATURES: lang.type.int-sizes
// MODE: compile
/* integer conversion rank order (LP64) */
_Static_assert(sizeof(char) <= sizeof(short), "");
_Static_assert(sizeof(short) <= sizeof(int), "");
_Static_assert(sizeof(int) <= sizeof(long), "");
_Static_assert(sizeof(long) <= sizeof(long long), "");
_Static_assert(sizeof(int) == sizeof(unsigned int), "");
_Static_assert(sizeof(long) == sizeof(unsigned long), "");
_Static_assert(sizeof(long long) == sizeof(unsigned long long), "");

int main(void) { return 0; }
