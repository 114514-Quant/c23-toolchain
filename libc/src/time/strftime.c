/* strftime.c — the C-locale date/time formatter of <time.h>. lean-c23
 * W2-LIBC-TIME.
 *
 * Every conversion of C23 §7.27.5.1 is supported. The E and O modifiers select
 * alternative representations, which in the "C" locale are the plain ones, so
 * they are skipped. The only time zone is UTC, so %z is "+0000" and %Z is
 * "UTC". Numeric conversions are zero-padded to their C23 width (%e is
 * space-padded); %Y/%G use at least four digits. Like the standard requires,
 * the function returns 0 and leaves the array alone when the output including
 * the terminating null does not fit.
 */
#include <time.h>
#include "tm_impl.h"

struct outbuf {
	char *p;
	size_t left;    /* room left, counting the terminating null */
	int full;       /* set when the output did not fit */
};

static void put_ch(struct outbuf *b, char c)
{
	if (b->left < 2) {
		b->full = 1;
		return;
	}
	*b->p++ = c;
	b->left--;
}

static void put_str(struct outbuf *b, const char *s)
{
	while (*s != '\0')
		put_ch(b, *s++);
}

/* Decimal digits of v, right-aligned in width, padded with pad. */
static void put_num(struct outbuf *b, long long v, int width, char pad)
{
	char tmp[24];
	int n = 0;

	if (v < 0) {
		put_ch(b, '-');
		v = -v;
	}
	do {
		tmp[n++] = (char)('0' + (int)(v % 10));
		v /= 10;
	} while (v > 0);
	while (n < width)
		tmp[n++] = pad;
	while (n > 0)
		put_ch(b, tmp[--n]);
}

/* ISO 8601 week date: the week number and its year are those of the Thursday
 * of the same Monday-based week (week 1 is the week containing the first
 * Thursday of its year). */
static void iso_week(const struct tm *tm, long long *year, int *week)
{
	long long d = __c23_days_from_civil((long long)tm->tm_year + 1900,
	                                     tm->tm_mon + 1, tm->tm_mday);
	long long thu = d - (tm->tm_wday + 6) % 7 + 3;
	long long y;
	int m, day;

	__c23_civil_from_days(thu, &y, &m, &day);
	*year = y;
	*week = (int)((thu - __c23_days_from_civil(y, 1, 1)) / 7) + 1;
}

size_t strftime(char *restrict s, size_t max, const char *restrict format,
                const struct tm *restrict tm)
{
	struct outbuf b;
	const char *f = format;
	long long year = (long long)tm->tm_year + 1900;
	long long yy = year % 100;      /* %y: year within the century */

	if (yy < 0)
		yy += 100;
	b.p = s;
	b.left = max;
	b.full = 0;
	while (*f != '\0') {
		if (*f != '%') {
			put_ch(&b, *f++);
			continue;
		}
		f++;
		if (*f == 'E' || *f == 'O')
			f++;               /* alternative forms: same in "C" */
		if (*f == '\0') {      /* trailing '%': undefined; emit it */
			put_ch(&b, '%');
			break;
		}
		switch (*f) {
		case 'a': put_str(&b, __c23_wday_abbr[tm->tm_wday]); break;
		case 'A': put_str(&b, __c23_wday_full[tm->tm_wday]); break;
		case 'b':
		case 'h': put_str(&b, __c23_mon_abbr[tm->tm_mon]); break;
		case 'B': put_str(&b, __c23_mon_full[tm->tm_mon]); break;
		case 'c':               /* "%a %b %e %H:%M:%S %Y" */
			put_str(&b, __c23_wday_abbr[tm->tm_wday]);
			put_ch(&b, ' ');
			put_str(&b, __c23_mon_abbr[tm->tm_mon]);
			put_ch(&b, ' ');
			put_num(&b, tm->tm_mday, 2, ' ');
			put_ch(&b, ' ');
			put_num(&b, tm->tm_hour, 2, '0');
			put_ch(&b, ':');
			put_num(&b, tm->tm_min, 2, '0');
			put_ch(&b, ':');
			put_num(&b, tm->tm_sec, 2, '0');
			put_ch(&b, ' ');
			put_num(&b, year, 4, '0');
			break;
		case 'C': put_num(&b, year / 100, 2, '0'); break;
		case 'd': put_num(&b, tm->tm_mday, 2, '0'); break;
		case 'D':               /* "%m/%d/%y" */
		case 'x':
			put_num(&b, tm->tm_mon + 1, 2, '0');
			put_ch(&b, '/');
			put_num(&b, tm->tm_mday, 2, '0');
			put_ch(&b, '/');
			put_num(&b, yy, 2, '0');
			break;
		case 'e': put_num(&b, tm->tm_mday, 2, ' '); break;
		case 'F':               /* "%Y-%m-%d" */
			put_num(&b, year, 4, '0');
			put_ch(&b, '-');
			put_num(&b, tm->tm_mon + 1, 2, '0');
			put_ch(&b, '-');
			put_num(&b, tm->tm_mday, 2, '0');
			break;
		case 'g':
		case 'G':
		case 'V': {
			long long iy;
			int iw;

			iso_week(tm, &iy, &iw);
			if (*f == 'g')
				put_num(&b, (iy % 100 + 100) % 100, 2, '0');
			else if (*f == 'G')
				put_num(&b, iy, 4, '0');
			else
				put_num(&b, iw, 2, '0');
			break;
		}
		case 'H': put_num(&b, tm->tm_hour, 2, '0'); break;
		case 'I': {             /* 12-hour clock [01, 12] */
			int h = tm->tm_hour % 12;

			if (h <= 0)
				h = 12;
			put_num(&b, h, 2, '0');
			break;
		}
		case 'j': put_num(&b, (long long)tm->tm_yday + 1, 3, '0'); break;
		case 'm': put_num(&b, tm->tm_mon + 1, 2, '0'); break;
		case 'M': put_num(&b, tm->tm_min, 2, '0'); break;
		case 'n': put_ch(&b, '\n'); break;
		case 'p': put_str(&b, tm->tm_hour < 12 ? "AM" : "PM"); break;
		case 'r':               /* "%I:%M:%S %p" */
		{
			int h = tm->tm_hour % 12;

			if (h <= 0)
				h = 12;
			put_num(&b, h, 2, '0');
			put_ch(&b, ':');
			put_num(&b, tm->tm_min, 2, '0');
			put_ch(&b, ':');
			put_num(&b, tm->tm_sec, 2, '0');
			put_ch(&b, ' ');
			put_str(&b, tm->tm_hour < 12 ? "AM" : "PM");
			break;
		}
		case 'R':               /* "%H:%M" */
			put_num(&b, tm->tm_hour, 2, '0');
			put_ch(&b, ':');
			put_num(&b, tm->tm_min, 2, '0');
			break;
		case 'S': put_num(&b, tm->tm_sec, 2, '0'); break;
		case 't': put_ch(&b, '\t'); break;
		case 'T':               /* "%H:%M:%S" */
		case 'X':
			put_num(&b, tm->tm_hour, 2, '0');
			put_ch(&b, ':');
			put_num(&b, tm->tm_min, 2, '0');
			put_ch(&b, ':');
			put_num(&b, tm->tm_sec, 2, '0');
			break;
		case 'u': put_num(&b, tm->tm_wday == 0 ? 7 : tm->tm_wday, 1, '0'); break;
		case 'U':               /* week of the year, Sunday first */
			put_num(&b, (tm->tm_yday + 7 - tm->tm_wday) / 7, 2, '0');
			break;
		case 'w': put_num(&b, tm->tm_wday, 1, '0'); break;
		case 'W':               /* week of the year, Monday first */
			put_num(&b, (tm->tm_yday + 7 - (tm->tm_wday + 6) % 7) / 7, 2, '0');
			break;
		case 'y': put_num(&b, yy, 2, '0'); break;
		case 'Y': put_num(&b, year, 4, '0'); break;
		case 'z': put_str(&b, "+0000"); break;
		case 'Z': put_str(&b, "UTC"); break;
		case '%': put_ch(&b, '%'); break;
		default:                /* unknown conversion: undefined; echo it */
			put_ch(&b, '%');
			put_ch(&b, *f);
			break;
		}
		f++;
	}
	if (b.full)
		return 0;
	if (max > 0)
		*b.p = '\0';
	return (size_t)(b.p - s);
}
