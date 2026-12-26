/* dfp_hdr_show.h — byte dumps for the FIX-P2-MAN102 header contract tests. */
#ifndef DFP_HDR_SHOW_H
#define DFP_HDR_SHOW_H
#include <stdio.h>
#include <string.h>
static void hx(const char *tag, const void *p, int n)
{
	const unsigned char *b = p;
	int i;

	printf("%s ", tag);
	for (i = n - 1; i >= 0; i--)
		printf("%02x", b[i]);
	printf("\n");
}
#define SHOW(x) do { __typeof__(x) v_ = (x); hx(#x, &v_, (int)sizeof v_); } while (0)
#endif
