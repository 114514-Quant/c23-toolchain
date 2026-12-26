/* dfp_show.h — byte-dump helpers for the PH3-DFP-LITERAL e2e tests.
 *
 * Each showNN prints the object representation of one decimal floating
 * constant as the raw memory bytes of the x86-64 object (little-endian
 * words, bytes in address order), matching the hex that
 * scripts/p3/dfp_literal_oracle.py gen-expected computes.  No decimal
 * arithmetic is performed here: the constant is folded by the compiler
 * under test and only memcpy'd. */
#ifndef DFP_SHOW_H
#define DFP_SHOW_H

#include <stdio.h>
#include <string.h>

static void show32(const char *tag, _Decimal32 x)
{
	unsigned char b[4];

	memcpy(b, &x, sizeof b);
	printf("%s %02x%02x%02x%02x\n", tag, b[0], b[1], b[2], b[3]);
}

static void show64(const char *tag, _Decimal64 x)
{
	unsigned char b[8];
	int i;

	memcpy(b, &x, sizeof b);
	printf("%s ", tag);
	for (i = 0; i < (int)sizeof b; i++)
		printf("%02x", b[i]);
	printf("\n");
}

static void show128(const char *tag, _Decimal128 x)
{
	unsigned char b[16];
	int i;

	memcpy(b, &x, sizeof b);
	printf("%s ", tag);
	for (i = 0; i < (int)sizeof b; i++)
		printf("%02x", b[i]);
	printf("\n");
}

#endif /* DFP_SHOW_H */
