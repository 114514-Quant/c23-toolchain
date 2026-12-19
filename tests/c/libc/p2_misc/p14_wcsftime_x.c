// FEATURES: libc.wchar.wcsftime libc.time.strftime
// MODE: run
// wcsftime %x matches strftime %x: "%m/%d/%y" in the "C" locale.
#include <string.h>
#include <time.h>
#include <wchar.h>

int main(void) {
    struct tm tm;
    char nb[64];
    wchar_t wb[64];
    size_t nn, nw;

    memset(&tm, 0, sizeof tm);
    tm.tm_sec = 5;
    tm.tm_min = 34;
    tm.tm_hour = 13;
    tm.tm_mday = 7;
    tm.tm_mon = 11;
    tm.tm_year = 123;
    tm.tm_wday = 4;
    tm.tm_yday = 340;
    tm.tm_isdst = 0;

    nn = strftime(nb, sizeof nb, "%x", &tm);
    nw = wcsftime(wb, 64, L"%x", &tm);
    if (nn != 8 || strcmp(nb, "12/07/23") != 0) return 1;
    if (nw != 8 || wcscmp(wb, L"12/07/23") != 0) return 2;
    nn = strftime(nb, sizeof nb, "%X", &tm);
    nw = wcsftime(wb, 64, L"%X", &tm);
    if (nn != 8 || strcmp(nb, "13:34:05") != 0) return 3;
    if (nw != 8 || wcscmp(wb, L"13:34:05") != 0) return 4;
    return 0;
}
