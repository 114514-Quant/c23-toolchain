// FEATURES: libc.time.strftime
// MODE: run
// strftime %x is "%m/%d/%y" in the "C" locale.
#include <string.h>
#include <time.h>

int main(void) {
    struct tm tm;
    char b[64];
    size_t n;

    memset(&tm, 0, sizeof tm);
    tm.tm_sec = 5;
    tm.tm_min = 34;
    tm.tm_hour = 13;
    tm.tm_mday = 7;
    tm.tm_mon = 11;  /* December */
    tm.tm_year = 123; /* 2023 */
    tm.tm_wday = 4;
    tm.tm_yday = 340;
    tm.tm_isdst = 0;

    if (strftime(b, sizeof b, "%x", &tm) != 8 || strcmp(b, "12/07/23") != 0)
        return 1;
    if (strftime(b, sizeof b, "%X", &tm) != 8 || strcmp(b, "13:34:05") != 0)
        return 2;
    if (strftime(b, sizeof b, "%d/%m/%y", &tm) != 8 ||
        strcmp(b, "07/12/23") != 0)
        return 3;
    return 0;
}
