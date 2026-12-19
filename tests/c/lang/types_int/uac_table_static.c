// FEATURES: lang.type.uac
// MODE: compile
/* Usual arithmetic conversions (LP64). */
_Static_assert(_Generic(1 + 1u, unsigned int: 1, default: 0) == 1, "int+uint");
_Static_assert(_Generic(1 + 1L, long: 1, default: 0) == 1, "int+long");
_Static_assert(_Generic(1 + 1UL, unsigned long: 1, default: 0) == 1, "int+ulong");
_Static_assert(_Generic(1 + 1LL, long long: 1, default: 0) == 1, "int+llong");
_Static_assert(_Generic(1 + 1ULL, unsigned long long: 1, default: 0) == 1, "int+ullong");
_Static_assert(_Generic(1u + 1L, long: 1, default: 0) == 1, "uint+long");
_Static_assert(_Generic(1u + 1UL, unsigned long: 1, default: 0) == 1, "uint+ulong");
_Static_assert(_Generic(1u + 1LL, long long: 1, default: 0) == 1, "uint+llong");
_Static_assert(_Generic(1u + 1ULL, unsigned long long: 1, default: 0) == 1, "uint+ullong");
_Static_assert(_Generic(1L + 1UL, unsigned long: 1, default: 0) == 1, "long+ulong");
_Static_assert(_Generic(_Generic(1L + 1LL, long long: 1, default: 0), int: 1, default: 0) == 1, "long+llong");
_Static_assert(_Generic(1LL + 1ULL, unsigned long long: 1, default: 0) == 1, "llong+ullong");
_Static_assert(_Generic(1UL + 1ULL, unsigned long long: 1, default: 0) == 1, "ulong+ullong");
_Static_assert(_Generic(1u + 1, unsigned int: 1, default: 0) == 1, "uint+int");
_Static_assert(_Generic(1L + 1, long: 1, default: 0) == 1, "long+int");
_Static_assert(_Generic(1UL + 1, unsigned long: 1, default: 0) == 1, "ulong+int");
_Static_assert(_Generic(1LL + 1, long long: 1, default: 0) == 1, "llong+int");
_Static_assert(_Generic(1ULL + 1, unsigned long long: 1, default: 0) == 1, "ullong+int");
_Static_assert(_Generic(1UL + 1L, unsigned long: 1, default: 0) == 1, "ulong+long");
_Static_assert(_Generic(1ULL + 1L, unsigned long long: 1, default: 0) == 1, "ullong+long");
_Static_assert(_Generic(1ULL + 1LL, unsigned long long: 1, default: 0) == 1, "ullong+llong");

int main(void) { return 0; }
