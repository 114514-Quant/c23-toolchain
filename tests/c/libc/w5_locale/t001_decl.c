// FEATURES: libc.locale.struct_lconv
// MODE: compile
#include <locale.h>
#include <stddef.h>

/* C23 7.11.2.1: struct lconv shall contain the members below
   (10 char * + 8 char from C17 + 6 int_* char members from C23 = 24). */
#define PTR_MEMBER(m) _Generic(&(((struct lconv *)0)->m), char **: 1, default: 0)
#define CHAR_MEMBER(m) _Generic(&(((struct lconv *)0)->m), char *: 1, default: 0)

_Static_assert(PTR_MEMBER(decimal_point), "decimal_point");
_Static_assert(PTR_MEMBER(thousands_sep), "thousands_sep");
_Static_assert(PTR_MEMBER(grouping), "grouping");
_Static_assert(PTR_MEMBER(mon_decimal_point), "mon_decimal_point");
_Static_assert(PTR_MEMBER(mon_thousands_sep), "mon_thousands_sep");
_Static_assert(PTR_MEMBER(mon_grouping), "mon_grouping");
_Static_assert(PTR_MEMBER(int_curr_symbol), "int_curr_symbol");
_Static_assert(PTR_MEMBER(currency_symbol), "currency_symbol");
_Static_assert(PTR_MEMBER(positive_sign), "positive_sign");
_Static_assert(PTR_MEMBER(negative_sign), "negative_sign");
_Static_assert(CHAR_MEMBER(int_frac_digits), "int_frac_digits");
_Static_assert(CHAR_MEMBER(frac_digits), "frac_digits");
_Static_assert(CHAR_MEMBER(p_cs_precedes), "p_cs_precedes");
_Static_assert(CHAR_MEMBER(n_cs_precedes), "n_cs_precedes");
_Static_assert(CHAR_MEMBER(p_sep_by_space), "p_sep_by_space");
_Static_assert(CHAR_MEMBER(n_sep_by_space), "n_sep_by_space");
_Static_assert(CHAR_MEMBER(p_sign_posn), "p_sign_posn");
_Static_assert(CHAR_MEMBER(n_sign_posn), "n_sign_posn");
_Static_assert(CHAR_MEMBER(int_p_cs_precedes), "int_p_cs_precedes");
_Static_assert(CHAR_MEMBER(int_n_cs_precedes), "int_n_cs_precedes");
_Static_assert(CHAR_MEMBER(int_p_sep_by_space), "int_p_sep_by_space");
_Static_assert(CHAR_MEMBER(int_n_sep_by_space), "int_n_sep_by_space");
_Static_assert(CHAR_MEMBER(int_p_sign_posn), "int_p_sign_posn");
_Static_assert(CHAR_MEMBER(int_n_sign_posn), "int_n_sign_posn");

static const size_t offs[] = {
  offsetof(struct lconv, decimal_point),
  offsetof(struct lconv, thousands_sep),
  offsetof(struct lconv, grouping),
  offsetof(struct lconv, mon_decimal_point),
  offsetof(struct lconv, mon_thousands_sep),
  offsetof(struct lconv, mon_grouping),
  offsetof(struct lconv, int_curr_symbol),
  offsetof(struct lconv, currency_symbol),
  offsetof(struct lconv, positive_sign),
  offsetof(struct lconv, negative_sign),
  offsetof(struct lconv, int_frac_digits),
  offsetof(struct lconv, frac_digits),
  offsetof(struct lconv, p_cs_precedes),
  offsetof(struct lconv, n_cs_precedes),
  offsetof(struct lconv, p_sep_by_space),
  offsetof(struct lconv, n_sep_by_space),
  offsetof(struct lconv, p_sign_posn),
  offsetof(struct lconv, n_sign_posn),
  offsetof(struct lconv, int_p_cs_precedes),
  offsetof(struct lconv, int_n_cs_precedes),
  offsetof(struct lconv, int_p_sep_by_space),
  offsetof(struct lconv, int_n_sep_by_space),
  offsetof(struct lconv, int_p_sign_posn),
  offsetof(struct lconv, int_n_sign_posn)
};

int main(void) {
  return offs[0] == (size_t)-1;
}
