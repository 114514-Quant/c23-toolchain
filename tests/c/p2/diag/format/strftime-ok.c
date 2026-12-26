// FEATURES: lang.diag.format lang.diag.warning
// MODE: compile
// CFLAGS: -Wall
#include <stdio.h>
/* <time.h> is outside the lint allow-list for non-libc tests, so declare
   strftime locally with the format attribute gcc uses to check it.  */
int strftime(char *s, unsigned n, const char *fmt, const void *tm)
    __attribute__((format(strftime, 3, 0)));

int main(void) { char b[32]; strftime(b, 32, "%Y-%m-%d %H:%M", 0); return 0; }
