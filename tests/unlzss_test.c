/*
 * Regression test for the LZSS decoder: an all-zero bitstream used to
 * send the distance/match loops into an infinite search. The decoder must
 * reject it and return.
 */
#include <stdio.h>
#include <string.h>

#include "lzss.h"
#include "vm.h"

/* Normally provided by main.c; this test links only the decoder. */
int debug_flag = 0;

int main(void)
{
	unsigned char output[LZSS_OUTPUT_SIZE];
	unsigned char *memory = get_memory_ptr(0);

	if (memory == NULL)
	{
		fprintf(stderr, "no VM memory\n");
		return 1;
	}

	memset(memory, 0, VM_MEMORY_SIZE);
	if (unlzss(output, 0, 0) == 0)
	{
		fprintf(stderr, "zero stream was accepted\n");
		return 1;
	}

	printf("ok: zero stream rejected\n");

	/* Distance code 17 is not a valid table index. This stream encodes
	 * such a distance, a direct copy, and then a valid end marker. The
	 * decoder must reject it rather than reading past the table. */
	memset(memory, 0, VM_MEMORY_SIZE);
	memory[20] = 1; /* first packed literal; table+17 for the old bug */
	memory[100] = 0x50;
	memory[101] = 0x34;
	memory[102] = 0x02;
	memory[103] = 0x00;
	if (unlzss(output, 100, 0) == 0)
	{
		fprintf(stderr, "out-of-range distance code accepted\n");
		return 1;
	}

	printf("ok: out-of-range distance code rejected\n");
	return 0;
}
