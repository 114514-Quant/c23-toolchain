/* t12_setenv.c — PH2-REV-LIBC behavior pin (PH2-POSIX-EXTRA).
 *
 * setenv()/putenv()/unsetenv() semantics per POSIX 7.24 / glibc:
 * setenv overwrite=0 keeps the old value; putenv replaces an existing
 * variable; unsetenv removes it.  Traced libc/src/posix/extra/env_posix.c:
 * appears correct — pinned here.
 */
// FEATURES: libc.stdlib_posix.setenv libc.stdlib_posix.unsetenv
// MODE: run
// EXIT: 0
// ORACLE: gcc
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int setenv(const char *, const char *, int);
extern int unsetenv(const char *);
extern int putenv(char *);
extern char *getenv(const char *);

int main(void) {
    if (setenv("RV_A", "one", 1) != 0)
        return 9;
    if (getenv("RV_A") == NULL || strcmp(getenv("RV_A"), "one") != 0)
        return 1;
    /* overwrite=0 must keep the existing value */
    if (setenv("RV_A", "two", 0) != 0)
        return 2;
    if (strcmp(getenv("RV_A"), "one") != 0)
        return 3;
    if (setenv("RV_A", "three", 1) != 0)
        return 4;
    if (strcmp(getenv("RV_A"), "three") != 0)
        return 5;
    /* putenv replaces the binding entirely */
    if (putenv("RV_B=four") != 0)
        return 6;
    if (getenv("RV_B") == NULL || strcmp(getenv("RV_B"), "four") != 0)
        return 7;
    if (putenv("RV_B=five") != 0)
        return 8;
    if (strcmp(getenv("RV_B"), "five") != 0)
        return 9;
    if (unsetenv("RV_A") != 0 || getenv("RV_A") != NULL)
        return 10;
    unsetenv("RV_B");
    return 0;
}
