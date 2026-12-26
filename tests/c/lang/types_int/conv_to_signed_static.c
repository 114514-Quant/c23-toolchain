// FEATURES: lang.type.int-conv
// MODE: compile
#include <limits.h>
/* C23: conversion to a signed type yields the value congruent mod 2^N
   (two's complement is mandatory) */
_Static_assert((signed char)200 == -56, "");
_Static_assert((signed char)128 == -128, "");
_Static_assert((short)32768 == -32768, "");
_Static_assert((short)70000 == 4464, "");
_Static_assert((int)4294967295L == -1, "");
_Static_assert((int)8589934591L == -1, "");
_Static_assert((int)2147483648u == INT_MIN, "");
_Static_assert((short)65535u == -1, "");
_Static_assert((signed char)255u == -1, "");
_Static_assert((long)18446744073709551615UL == -1L, "");
_Static_assert((int)0xFFFFFFFFL == -1, "");
_Static_assert((int)0x100000000L == 0, "");
_Static_assert((int)0x100000001L == 1, "");

int main(void) { return 0; }
