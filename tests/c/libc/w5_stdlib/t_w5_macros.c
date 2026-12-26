// FEATURES: libc.stdlib.EXIT_SUCCESS libc.stdlib.EXIT_FAILURE libc.stdlib.RAND_MAX libc.stdlib.MB_CUR_MAX
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.1/7.22.2: EXIT_SUCCESS and EXIT_FAILURE are distinct integer
 * constant expressions; RAND_MAX is at least 32767; MB_CUR_MAX is at
 * least 1. */
#include <stdlib.h>

int main(void)
{
    if (EXIT_SUCCESS == EXIT_FAILURE)
        return 1;
    if (RAND_MAX < 32767)
        return 2;
    if (MB_CUR_MAX < 1)
        return 3;
    /* the macros are integer constant expressions */
    enum { OK1 = EXIT_SUCCESS, OK2 = EXIT_FAILURE };
    return OK1 == EXIT_SUCCESS && OK2 == EXIT_FAILURE ? 0 : 4;
}
