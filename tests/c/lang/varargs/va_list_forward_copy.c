// FEATURES: lang.func.varargs lang.func.va-copy
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* helper consumes the first n ints of a va_list */
static int head_sum(int n, va_list ap) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += va_arg(ap, int);
  return s;
}

/* caller keeps its own list valid: it passes a COPY to the helper,
   then continues reading the original afterwards */
static int split(int n, ...) {
  va_list ap, copy;
  int head, tail = 0;
  va_start(ap, n);
  va_copy(copy, ap);
  head = head_sum(n, copy);
  va_end(copy);
  for (int i = 0; i < n; i++)
    tail += va_arg(ap, int);
  va_end(ap);
  return head * 100 + tail;
}

int main(void) {
  printf("%d\n", split(2, 3, 4));       /* head=7, tail=7 -> 707 */
  printf("%d\n", split(3, 1, 2, 3));    /* head=6, tail=6 -> 606 */
  return 0;
}
