// FEATURES: libc.locale.localeconv libc.locale.struct_lconv libc.locale.setlocale
// EXIT: 0
// ORACLE: any
#include <locale.h>

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int main(void) {
    if (setlocale(LC_ALL, "C") == 0) return 1;
    struct lconv *lc = localeconv();
    if (lc == 0) return 2;

    /* numeric conventions of the "C" locale */
    if (!streq(lc->decimal_point, ".")) return 3;
    if (!streq(lc->thousands_sep, "")) return 4;
    if (!streq(lc->grouping, "")) return 5;

    /* monetary conventions: all empty strings, all char members CHAR_MAX */
    if (!streq(lc->mon_decimal_point, "")) return 6;
    if (!streq(lc->mon_thousands_sep, "")) return 7;
    if (!streq(lc->mon_grouping, "")) return 8;
    if (!streq(lc->positive_sign, "")) return 9;
    if (!streq(lc->negative_sign, "")) return 10;
    if (!streq(lc->currency_symbol, "")) return 11;
    if (!streq(lc->int_curr_symbol, "")) return 12;
    if (lc->frac_digits != (char)127) return 13;         /* CHAR_MAX */
    if (lc->int_frac_digits != (char)127) return 14;
    if (lc->p_cs_precedes != (char)127) return 15;
    if (lc->n_cs_precedes != (char)127) return 16;
    if (lc->p_sign_posn != (char)127) return 17;
    if (lc->n_sign_posn != (char)127) return 18;
    return 0;
}
