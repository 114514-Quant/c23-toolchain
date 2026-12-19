// FEATURES: lang.decl.tentative
// MODE: run
// ORACLE: clang
// EXIT: 0
#include <stdio.h>

int arr[3];
int arr[3];

int main(void) {
    printf("%d %d\n", arr[0], arr[2]);
    return 0;
}
