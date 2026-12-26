// Quantum operations: quantum, llquantexp, samequantum (bid64 + spot 32/128).
// FEATURES: libc.stdlib.strtod
// MODE: run
// ORACLE: none
#include <stdio.h>

typedef unsigned int u32t;
typedef unsigned long long u64t;
typedef struct { unsigned long long lo, hi; } b128t;

long long __c23_bid64_quantum(u64t a);
long long __c23_bid64_llquantexp(u64t a);
int __c23_bid64_samequantum(u64t a, u64t b);
long long __c23_bid32_quantum(u32t a);
int __c23_bid32_samequantum(u32t a, u32t b);
long long __c23_bid128_quantum(const b128t *a);
int __c23_bid128_samequantum(const b128t *a, const b128t *b);
u64t __c23_bid64_from_str(const char *s, char **e);
u32t __c23_bid32_from_str(const char *s, char **e);
void __c23_bid128_from_str(b128t *o, const char *s, char **e);

static const char *const sv[] = {
	"1.00", "1e2", "0.001", "1", "inf", "nan",
};

int main(void)
{
	u64t v[6];
	for (int i = 0; i < 6; i++)
		v[i] = __c23_bid64_from_str(sv[i], 0);
	for (int i = 0; i < 6; i++)
		printf("%s q=%lld lq=%lld\n", sv[i],
		       __c23_bid64_quantum(v[i]), __c23_bid64_llquantexp(v[i]));
	for (int i = 0; i < 6; i++) {
		printf("sq");
		for (int j = 0; j < 6; j++)
			printf(" %d", __c23_bid64_samequantum(v[i], v[j]));
		printf("\n");
	}
	printf("b32 %lld %d\n",
	       __c23_bid32_quantum(__c23_bid32_from_str("1.25", 0)),
	       __c23_bid32_samequantum(__c23_bid32_from_str("1.25", 0),
				       __c23_bid32_from_str("9.87", 0)));
	return 0;
}
