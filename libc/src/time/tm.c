/* tm.c — calendar conversions of <time.h>: gmtime()/localtime(), mktime()/
 * timegm() and asctime()/ctime(). lean-c23 W2-LIBC-TIME.
 *
 * The library has one time zone, UTC (docs/DESIGN.md §2), so localtime() is
 * gmtime() and mktime() is timegm(). mktime()/timegm() accept out-of-range
 * fields and normalize them (C23 §7.27.2.3); the normalized fields are
 * written back through __c23_tm_from_secs so both directions share one code
 * path. asctime() formats the fixed C-locale layout "Www Mmm dd hh:mm:ss
 * yyyy\n" (25 characters plus the terminator).
 */
#include <time.h>
#include "tm_impl.h"

const char __c23_wday_abbr[7][4] = {
	"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
};
const char __c23_wday_full[7][10] = {
	"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday",
	"Saturday"
};
const char __c23_mon_abbr[12][4] = {
	"Jan", "Feb", "Mar", "Apr", "May", "Jun",
	"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};
const char __c23_mon_full[12][10] = {
	"January", "February", "March", "April", "May", "June",
	"July", "August", "September", "October", "November", "December"
};

long long __c23_days_from_civil(long long y, int m, int d)
{
	long long era;
	unsigned yoe, doy, doe;

	y -= m <= 2;
	era = (y >= 0 ? y : y - 399) / 400;
	yoe = (unsigned)(y - era * 400);                            /* [0, 399] */
	doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u   /* [0, 365] */
	    + (unsigned)d - 1u;
	doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;             /* [0, 146096] */
	return era * 146097 + (long long)doe - 719468;
}

void __c23_civil_from_days(long long z, long long *y, int *m, int *d)
{
	long long era, yr;
	unsigned doe, yoe, doy, mp, day;

	z += 719468;
	era = (z >= 0 ? z : z - 146096) / 146097;
	doe = (unsigned)(z - era * 146097);                         /* [0, 146096] */
	yoe = (doe - doe / 1460u + doe / 36524u - doe / 146096u) / 365u;  /* [0, 399] */
	yr = (long long)yoe + era * 400;
	doy = doe - (365u * yoe + yoe / 4u - yoe / 100u);            /* [0, 365] */
	mp = (5u * doy + 2u) / 153u;                                 /* [0, 11] */
	day = doy - (153u * mp + 2u) / 5u + 1u;                      /* [1, 31] */
	*m = (int)mp + (mp < 10u ? 3 : -9);
	*y = yr + (*m <= 2);
	*d = (int)day;
}

int __c23_tm_from_secs(time_t t, struct tm *tm)
{
	long long days, secs, y;
	int m, d;

	days = (long long)(t / 86400);
	secs = (long long)(t % 86400);
	if (secs < 0) {              /* C division truncates; make it floor */
		secs += 86400;
		days--;
	}
	__c23_civil_from_days(days, &y, &m, &d);
	if (y - 1900 > 2147483647LL || y - 1900 < -2147483648LL)
		return -1;
	tm->tm_year = (int)(y - 1900);
	tm->tm_mon = m - 1;
	tm->tm_mday = d;
	tm->tm_hour = (int)(secs / 3600);
	tm->tm_min = (int)(secs / 60 % 60);
	tm->tm_sec = (int)(secs % 60);
	tm->tm_wday = (int)(((days + 4) % 7 + 7) % 7);  /* 1970-01-01: Thursday */
	tm->tm_yday = (int)(days - __c23_days_from_civil(y, 1, 1));
	tm->tm_isdst = 0;
	return 0;
}

int __c23_secs_from_tm(const struct tm *tm, time_t *out)
{
	long long y, mon, days, secs, t;

	/* normalize the month into [0, 11], carrying into the year */
	y = (long long)tm->tm_year + 1900;
	mon = tm->tm_mon;
	y += mon / 12;
	mon %= 12;
	if (mon < 0) {
		mon += 12;
		y--;
	}
	/* seconds of the day (fields may be out of range) */
	secs = (long long)tm->tm_hour * 3600 + (long long)tm->tm_min * 60
	     + tm->tm_sec;
	/* days since the epoch: the first of the month plus (mday - 1) */
	days = __c23_days_from_civil(y, (int)mon + 1, 1)
	     + (long long)tm->tm_mday - 1;
	if (days > 106751991167300LL || days < -106751991167300LL)
		return -1;                /* days * 86400 would not fit in time_t */
	t = days * 86400;
	if (secs > 0 ? t > 9223372036854775807LL - secs
	             : t < -9223372036854775807LL - 1 - secs)
		return -1;
	*out = (time_t)(t + secs);
	return 0;
}

static time_t normalize(struct tm *tm)
{
	time_t t;

	if (__c23_secs_from_tm(tm, &t) < 0)
		return (time_t)-1;
	if (__c23_tm_from_secs(t, tm) < 0)
		return (time_t)-1;
	return t;
}

time_t timegm(struct tm *tm)
{
	return normalize(tm);
}

time_t mktime(struct tm *tm)
{
	return normalize(tm);         /* one time zone: UTC (docs/DESIGN.md §2) */
}

static struct tm tm_buf;

struct tm *gmtime(const time_t *timer)
{
	if (__c23_tm_from_secs(*timer, &tm_buf) < 0)
		return 0;
	return &tm_buf;
}

struct tm *gmtime_r(const time_t *timer, struct tm *result)
{
	if (__c23_tm_from_secs(*timer, result) < 0)
		return 0;
	return result;
}

struct tm *localtime(const time_t *timer)
{
	return gmtime(timer);
}

struct tm *localtime_r(const time_t *timer, struct tm *result)
{
	return gmtime_r(timer, result);
}

static char asctime_buf[40];

char *asctime_r(const struct tm *tm, char *buf)
{
	/* "Www Mmm dd hh:mm:ss yyyy\n" — 25 characters plus the terminator;
	 * the caller's array must hold at least 26 bytes (C23 §7.29.3.1) */
	char *p = buf;
	long long year = (long long)tm->tm_year + 1900;
	int i, v;

	for (i = 0; i < 3; i++)
		*p++ = __c23_wday_abbr[tm->tm_wday][i];
	*p++ = ' ';
	for (i = 0; i < 3; i++)
		*p++ = __c23_mon_abbr[tm->tm_mon][i];
	v = tm->tm_mday;                          /* %3d: width 3, spaces */
	if (v < 10) {
		*p++ = ' ';
		*p++ = ' ';
	} else {
		*p++ = ' ';
		*p++ = (char)('0' + v / 10);
	}
	*p++ = (char)('0' + v % 10);
	*p++ = ' ';
	v = tm->tm_hour;
	*p++ = (char)('0' + v / 10);
	*p++ = (char)('0' + v % 10);
	*p++ = ':';
	v = tm->tm_min;
	*p++ = (char)('0' + v / 10);
	*p++ = (char)('0' + v % 10);
	*p++ = ':';
	v = tm->tm_sec;
	*p++ = (char)('0' + v / 10);
	*p++ = (char)('0' + v % 10);
	*p++ = ' ';
	if (year < 0) {                           /* %d: no padding */
		*p++ = '-';
		year = -year;
	}
	{
		char tmp[20];
		int n = 0;
		do {
			tmp[n++] = (char)('0' + (int)(year % 10));
			year /= 10;
		} while (year > 0 && n < 19);
		while (n > 0)
			*p++ = tmp[--n];
	}
	*p++ = '\n';
	*p = '\0';
	return buf;
}

char *asctime(const struct tm *tm)
{
	return asctime_r(tm, asctime_buf);
}

char *ctime(const time_t *timer)
{
	return asctime(localtime(timer));
}

char *ctime_r(const time_t *timer, char *buf)
{
	struct tm tm;

	if (localtime_r(timer, &tm) == 0)
		return 0;
	return asctime_r(&tm, buf);
}
