// FEATURES: libc.time.strftime libc.time.struct_tm
// EXIT: 0
// ORACLE: any
#include <time.h>

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int main(void) {
    time_t t = 951782400;              /* 2000-02-29 00:00:00 UTC */
    struct tm tm;
    if (gmtime_r(&t, &tm) == 0) return 1;
    char buf[64];
    size_t n = strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tm);
    if (n != 19) return 2;
    if (!streq(buf, "2000-02-29 00:00:00")) return 3;

    n = strftime(buf, sizeof buf, "%F %T", &tm);
    if (n != 19) return 4;
    if (!streq(buf, "2000-02-29 00:00:00")) return 5;

    n = strftime(buf, sizeof buf, "%%|%y|%D|%e", &tm);
    if (!streq(buf, "%|00|02/29/00|29")) return 6;
    return 0;
}
