/* locale.h — C23 (ISO/IEC 9899:2024) §7.11. lean-c23 Wave-1 specification.
 *
 * The library supports exactly one locale, "C" (docs/DESIGN.md §2: UTF-8
 * multibyte encoding in the "C" locale). setlocale only accepts "C" (and the
 * empty string, which selects "C"); any other locale request returns NULL.
 */
#ifndef _C23_LOCALE_H
#define _C23_LOCALE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Category macros (C23 §7.11p3). */
#define LC_ALL      0
#define LC_COLLATE  1
#define LC_CTYPE    2
#define LC_MONETARY 3
#define LC_NUMERIC  4
#define LC_TIME     5

/* Numeric and monetary formatting conventions for the current locale
 * (C23 §7.11.2.1). In the "C" locale every char member is CHAR_MAX and every
 * string member other than decimal_point is the empty string. */
struct lconv {
  char *decimal_point;
  char *thousands_sep;
  char *grouping;
  char *int_curr_symbol;
  char *currency_symbol;
  char *mon_decimal_point;
  char *mon_thousands_sep;
  char *mon_grouping;
  char *positive_sign;
  char *negative_sign;
  char int_frac_digits;
  char int_p_cs_precedes;
  char int_p_sep_by_space;
  char int_n_cs_precedes;
  char int_n_sep_by_space;
  char int_p_sign_posn;
  char int_n_sign_posn;
  char frac_digits;
  char p_cs_precedes;
  char n_cs_precedes;
  char p_sep_by_space;
  char n_sep_by_space;
  char p_sign_posn;
  char n_sign_posn;
};

/* Selects the portion of the locale named by locale for the categories in
 * category. Returns the string associated with the new locale on success
 * (the caller must not modify it), NULL on failure. A NULL locale queries
 * the current setting without changing it. */
char *setlocale(int category, const char *locale);

/* Returns a pointer to a filled-in struct lconv for the current locale.
 * The pointed-to object and all strings it refers to must not be modified. */
struct lconv *localeconv(void);

#ifdef __cplusplus
}
#endif

#endif /* !_C23_LOCALE_H */
