// FEATURES: lang.gnu.attr-aligned
// MODE: compile-fail
// ORACLE: gcc
// DIAG: alignment of array elements is greater than element size
// An array whose element alignment exceeds the element size cannot keep
// elements 1..n-1 on the required boundary; GCC rejects the declaration at
// the array construction.
typedef int ai8 __attribute__((aligned(8)));
ai8 garr[3];
int main(void) { ai8 larr[2]; return 0; }
