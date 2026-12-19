// FEATURES: libc.stdlib.getenv libc.stddef.NULL
// MODE: run
// EXIT: 0
// ORACLE: any
/* getenv of a name that is not in the environment returns NULL,
 * consistently across calls. */
#include <stdlib.h>

int main(void)
{
    char *a = getenv("__c23_no_such_variable_9q3h__");
    if (a != NULL)
        return 1;
    char *b = getenv("__c23_no_such_variable_9q3h__");
    if (b != NULL)
        return 2;
    return 0;
}
