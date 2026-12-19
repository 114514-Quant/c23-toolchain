// t06_enetreset: strerror(ENETRESET) uses the glibc wording (it used to
// fall through to "Unknown error 102").
// FEATURES: libc.string.strerror libc.errno.errno
#include <errno.h>
#include <string.h>

int main(void)
{
    if (ENETRESET != 102)
        return 1;
    if (strcmp(strerror(ENETRESET), "Network dropped connection on reset") != 0)
        return 2;
    if (strcmp(strerror(102), "Network dropped connection on reset") != 0)
        return 3;
    return 0;
}
