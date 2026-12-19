// FEATURES: libc.stdlib.getenv
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.4.5: getenv returns a null pointer for names not present in the
 * environment. */
#include <stdlib.h>
#include <string.h>

int main(void)
{
    /* names that cannot exist in any sane environment */
    if (getenv("W5_STDLIB_NO_SUCH_VARIABLE_9Q3Z") != NULL)
        return 1;
    if (getenv("ANOTHER_MISSING_NAME_7X2Y") != NULL)
        return 2;
    if (getenv("") != NULL)
        return 3; /* an empty name matches no "name=value" entry */
    if (getenv("PATH_WITH_EQUALS_IN_NAME=x") != NULL)
        return 4; /* the '=' is not part of a name */
    /* getenv(NULL) is not defined to be meaningful; only check the
     * missing-name contract above. */
    return 0;
}
