// FEATURES: lang.gnu.asm-extended
// MODE: run
#include <stdio.h>
int main(void) {
  /* a raw write(2) syscall: nr in %rax, fd in %rdi, buf in %rsi, count in %rdx */
  const char *msg = "syscall ok\n";
  long ret = 1;
  __asm__ volatile ("syscall"
                    : "+a"(ret)
                    : "D"(1L), "S"((long)msg), "d"(11L)
                    : "memory", "r11", "cc");
  printf("wrote %ld\n", ret == 11);
  return 0;
}
