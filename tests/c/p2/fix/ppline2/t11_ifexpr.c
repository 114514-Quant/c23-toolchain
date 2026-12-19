// FEATURES: pp.predef-file-line pp.predef-date-time
// MODE: pp
// ORACLE: gcc
// The dynamic builtins evaluate normally in #if expressions (gcc 13).
#if __LINE__ != 5
#error bad __LINE__ in #if
#endif
#if __LINE__ - 4 != 4
#error bad arithmetic
#endif
#if defined(__LINE__) && __LINE__ > 0
int ok1 = 1;
#endif
#if __LINE__ == 14
int ok2 = 1;
#endif
#if 0
#elif __LINE__ > 0
int ok3 = 1;
#endif
