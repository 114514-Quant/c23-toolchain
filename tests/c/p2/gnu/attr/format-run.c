// FEATURES: lang.gnu.attr-format lang.gnu.attribute
// MODE: run
#include <stdio.h>
#include <stdarg.h>
__attribute__((format(printf, 1, 2))) int mylog(const char *fmt, ...);
int mylog(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap); return 0; }
int main(void) {
  mylog("n=%d\n", 5);
  return 0;
}
