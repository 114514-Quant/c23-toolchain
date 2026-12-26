// FEATURES: libc.locale.setlocale libc.locale.LC_ALL libc.locale.LC_COLLATE libc.locale.LC_CTYPE libc.locale.LC_MONETARY libc.locale.LC_NUMERIC libc.locale.LC_TIME
// EXIT: 0
// ORACLE: any
#include <locale.h>

int main(void) {
    int cats[6];
    cats[0] = LC_ALL;
    cats[1] = LC_COLLATE;
    cats[2] = LC_CTYPE;
    cats[3] = LC_MONETARY;
    cats[4] = LC_NUMERIC;
    cats[5] = LC_TIME;
    /* the six category macros are distinct */
    for (int i = 0; i < 6; i++)
        for (int j = i + 1; j < 6; j++)
            if (cats[i] == cats[j]) return 1;
    for (int i = 0; i < 6; i++)
        if (setlocale(cats[i], "C") == 0) return 2 + i;
    return 0;
}
