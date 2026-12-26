/* Source of the checked-in aux/xa_dfp_callee.s: a callee taking decimal
 * floating parameters and returning decimal results, as a DFP-capable gcc
 * would compile it (gcc -O0 -S -mabi=sysv).  The .s is checked in because
 * no DFP-capable gcc exists on the build machine; it is hand-written to
 * the x86-64 psABI and verified by running the suite. */
_Decimal32 d32_add(_Decimal32 a, _Decimal32 b) { return a + b; }
_Decimal64 d64_add(_Decimal64 a, _Decimal64 b) { return a + b; }
_Decimal128 d128_sub(_Decimal128 a, _Decimal128 b) { return a - b; }
