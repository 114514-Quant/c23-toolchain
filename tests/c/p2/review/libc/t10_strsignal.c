/* t10_strsignal.c — PH2-REV-LIBC behavior pin (PH2-POSIX-PROC).
 *
 * strsignal() strings must match glibc's sys_siglist wording.  Traced
 * libc/src/string/strerror.c sigmap: matches — pinned here.
 */
// FEATURES: libc.string_posix.strsignal
// MODE: run
// EXIT: 0
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char *strsignal(int);

int main(void) {
    static const struct { int sig; const char *msg; } want[] = {
        {1, "Hangup"},
        {2, "Interrupt"},
        {3, "Quit"},
        {6, "Aborted"},
        {8, "Floating point exception"},
        {9, "Killed"},
        {11, "Segmentation fault"},
        {13, "Broken pipe"},
        {14, "Alarm clock"},
        {15, "Terminated"},
        {17, "Child exited"},
        {18, "Continued"},
        {19, "Stopped (signal)"},
        {20, "Stopped"},
        {21, "Stopped (tty input)"},
        {22, "Stopped (tty output)"},
    };
    for (size_t i = 0; i < sizeof(want) / sizeof(want[0]); i++)
        if (strcmp(strsignal(want[i].sig), want[i].msg) != 0)
            return (int)i + 1;
    return 0;
}
