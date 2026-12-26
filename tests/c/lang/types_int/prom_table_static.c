// FEATURES: lang.type.promotion
// MODE: compile
/* Integer promotions: char, unsigned char, short, unsigned short and
   _Bool all promote to int; int stays int. */
_Static_assert(_Generic((char)1 + (char)1, int: 1, default: 0) == 1, "char+char");
_Static_assert(_Generic((unsigned char)1 + (unsigned char)1, int: 1, default: 0) == 1, "uchar+uchar");
_Static_assert(_Generic((short)1 + (short)1, int: 1, default: 0) == 1, "short+short");
_Static_assert(_Generic((unsigned short)1 + (unsigned short)1, int: 1, default: 0) == 1, "ushort+ushort");
_Static_assert(_Generic((char)1 * (char)1, int: 1, default: 0) == 1, "char*char");
_Static_assert(_Generic(-(char)1, int: 1, default: 0) == 1, "-char");
_Static_assert(_Generic(+(char)1, int: 1, default: 0) == 1, "+char");
_Static_assert(_Generic(~(unsigned short)1, int: 1, default: 0) == 1, "~ushort");
_Static_assert(_Generic(~(unsigned char)1, int: 1, default: 0) == 1, "~uchar");
_Static_assert(_Generic(1 + 1, int: 1, default: 0) == 1, "int+int");
_Static_assert(_Generic(1u + 1u, unsigned int: 1, default: 0) == 1, "uint+uint");
_Static_assert(_Generic(-1u, unsigned int: 1, default: 0) == 1, "-uint");
_Static_assert(_Generic(~1u, unsigned int: 1, default: 0) == 1, "~uint");
_Static_assert(_Generic(1L + 1L, long: 1, default: 0) == 1, "long+long");
_Static_assert(_Generic(-1L, long: 1, default: 0) == 1, "-long");
_Static_assert(_Generic(1UL + 1UL, unsigned long: 1, default: 0) == 1, "ulong+ulong");
_Static_assert(_Generic(1LL + 1LL, long long: 1, default: 0) == 1, "llong+llong");
_Static_assert(_Generic(1ULL + 1ULL, unsigned long long: 1, default: 0) == 1, "ullong+ullong");
_Static_assert(_Generic((char)1 << 1, int: 1, default: 0) == 1, "char<<1");
_Static_assert(_Generic(1 << 1, int: 1, default: 0) == 1, "int<<1");
_Static_assert(_Generic(1L << 1, long: 1, default: 0) == 1, "long<<1");

int main(void) { return 0; }
