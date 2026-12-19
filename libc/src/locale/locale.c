/* locale.c — the "C" locale: setlocale() and localeconv(). lean-c23
 * W2-LIBC-TIME.
 *
 * docs/DESIGN.md §2: the library supports exactly one locale, "C" (UTF-8
 * multibyte encoding). setlocale() accepts "C", "" (both select "C"), and
 * the aliases "POSIX" (mandated by POSIX as an alias of "C"; glibc also
 * answers "C" for it) and "C.UTF-8" / "C.utf8" (glibc spellings for the
 * UTF-8 C locale — our only locale already uses the UTF-8 encoding, so
 * they select the same locale). All of them return "C". Any other request
 * is rejected with NULL, leaving the current setting unchanged; a NULL
 * locale argument queries the current setting. Every category always
 * holds "C", so one string serves them all.
 */
#include <limits.h>
#include <locale.h>
#include <string.h>

static char current_locale[] = "C";

char *setlocale(int category, const char *locale)
{
	if (category < LC_ALL || category > LC_TIME)
		return 0;         /* not one of the six category macros */
	if (locale == 0)
		return current_locale;
	if (locale[0] == '\0' || (locale[0] == 'C' && locale[1] == '\0'))
		return current_locale;
	if (locale[0] == 'P' && strcmp(locale, "POSIX") == 0)
		return current_locale; /* POSIX-mandated alias of "C" */
	if (locale[0] == 'C' &&
	    (strcmp(locale, "C.UTF-8") == 0 || strcmp(locale, "C.utf8") == 0))
		return current_locale; /* same locale: already UTF-8 */
	return 0;
}

struct lconv *localeconv(void)
{
	static char decimal_point[] = ".";
	static char empty[] = "";
	/* "C" locale values (C23 §7.11.2.1p3): decimal_point ".", every other
	 * string member empty, every char member CHAR_MAX. */
	static struct lconv c = {
		decimal_point, empty, empty, empty, empty,
		empty, empty, empty, empty, empty,
		CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
		CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX, CHAR_MAX,
		CHAR_MAX, CHAR_MAX
	};

	return &c;
}
