// FEATURES: lang.type.int-conv
// MODE: compile
/* conversion to unsigned: value modulo 2^N */
_Static_assert((unsigned char)-1 == 255, "");
_Static_assert((unsigned char)-128 == 128, "");
_Static_assert((unsigned short)-1 == 65535, "");
_Static_assert((unsigned short)-32768 == 32768, "");
_Static_assert((unsigned int)-1 == 4294967295u, "");
_Static_assert((unsigned long)-1L == 18446744073709551615UL, "");
_Static_assert((unsigned char)300 == 44, "");
_Static_assert((unsigned char)256 == 0, "");
_Static_assert((unsigned char)257 == 1, "");
_Static_assert((unsigned short)65536 == 0, "");
_Static_assert((unsigned short)65537 == 1, "");

int main(void) { return 0; }
