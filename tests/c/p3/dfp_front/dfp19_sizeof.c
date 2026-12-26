// PH3: sizeof / _Alignof of the decimal floating types (4/8/16).
#include <stdio.h>

int main(void)
{
	printf("%zu %zu\n", sizeof(_Decimal32), _Alignof(_Decimal32));
	printf("%zu %zu\n", sizeof(_Decimal64), _Alignof(_Decimal64));
	printf("%zu %zu\n", sizeof(_Decimal128), _Alignof(_Decimal128));
	_Decimal32 a;
	_Decimal64 b;
	_Decimal128 c;
	printf("%zu %zu %zu\n", sizeof a, sizeof b, sizeof c);
	return 0;
}
