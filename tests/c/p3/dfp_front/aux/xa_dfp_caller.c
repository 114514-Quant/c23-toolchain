/* Source of the checked-in aux/xa_dfp_caller.s: a caller passing decimal
 * constants to decimal-taking functions, as a DFP-capable gcc would
 * compile it (gcc -O0 -S -mabi=sysv). */
extern _Decimal32 add32(_Decimal32 a, _Decimal32 b);
extern _Decimal64 add64(_Decimal64 a, _Decimal64 b);
extern _Decimal128 sub128(_Decimal128 a, _Decimal128 b);
extern int eq32(_Decimal32 a, _Decimal32 b);
extern int eq64(_Decimal64 a, _Decimal64 b);
extern int eq128(_Decimal128 a, _Decimal128 b);

int run32(void) { return eq32(add32(1.5df, 2.5df), 4.0df); }
int run64(void) { return eq64(add64(1.5dd, 2.5dd), 4.0dd); }
int run128(void) { return eq128(sub128(2.5dl, 0.5dl), 2.0dl); }
