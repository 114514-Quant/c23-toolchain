#ifndef ABI_HELPER_H
#define ABI_HELPER_H
typedef struct { int a, b; } R2;
long aux_sum10(long a, long b, long c, long d, long e,
               long f, long g, long h, long i, long j);
R2 aux_mk(int a, int b);
int aux_apply(R2 r, int k);
#endif
