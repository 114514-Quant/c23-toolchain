// FEATURES: libc.signal.sig_atomic_t libc.signal.SIGABRT libc.signal.SIGSEGV
// MODE: run
// EXIT: 0
#include <signal.h>

int main(void) {
    sig_atomic_t a = 100;
    sig_atomic_t b = a * 2;
    if (b != 200) return 1;
    a = SIGABRT;
    if (a != SIGABRT) return 2;
    a = SIGSEGV;
    if (a != SIGSEGV) return 3;
    return 0;
}
