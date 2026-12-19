#include <stdio.h>
int main(void) {
#ifdef __STDC_VERSION__
    printf("__STDC_VERSION__ = %ld\n", (long)__STDC_VERSION__);
#endif
#ifdef __STRICT_ANSI__
    printf("__STRICT_ANSI__ defined\n");
#else
    printf("__STRICT_ANSI__ not defined\n");
#endif
    return 0;
}
