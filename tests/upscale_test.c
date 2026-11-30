/*
 * Regression test for the Scale3x upscaler.
 *
 * The bottom-left output pixel of the 3x3 block (E3) used the top-right
 * diagonal test (B == F) instead of the bottom-left one (D == H). The
 * pattern below makes the two rules disagree, so the old code painted
 * the center color where it should have painted the bottom-left color.
 */
#include <stdio.h>

#include "upscale.h"

#define SRC_W 3
#define SRC_H 3
#define DST_W (SRC_W * 3)
#define DST_H (SRC_H * 3)

int main(void)
{
	/* A B C / D E F / G H I for the pixel under test (center). */
	static const unsigned char src[SRC_H][SRC_W] =
	{
		{ 4, 0, 5 },
		{ 1, 3, 2 },
		{ 5, 1, 5 }
	};
	unsigned char dst[DST_H][DST_W];
	/* Expected 3x3 block for the center source pixel. */
	static const unsigned char expected[3][3] =
	{
		{ 3, 3, 3 },
		{ 1, 3, 2 },
		{ 1, 1, 3 }
	};
	int y, x;

	upscale3x(&dst[0][0], DST_W, &src[0][0], SRC_W, SRC_W, SRC_H);

	for (y = 0; y < 3; y++)
	{
		for (x = 0; x < 3; x++)
		{
			unsigned char got = dst[3 + y][3 + x];

			if (got != expected[y][x])
			{
				fprintf(stderr,
					"scale3x: center pixel (%d,%d) is %d, expected %d\n",
					x, y, got, expected[y][x]);
				return 1;
			}
		}
	}

	printf("ok: scale3x center block\n");
	return 0;
}
