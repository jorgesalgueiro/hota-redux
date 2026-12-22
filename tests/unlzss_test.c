/*
 * Regression test for the LZSS decoder: an all-zero bitstream used to
 * send the distance/match loops into an infinite search. The decoder must
 * reject it and return.
 */
#include <limits.h>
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

	/* Out-of-range source pointers must be rejected before any pointer
	 * arithmetic on them (which could overflow). */
	if (unlzss(output, -4, 0) == 0 ||
		unlzss(output, VM_MEMORY_SIZE, 0) == 0 ||
		unlzss(output, 0, -1) == 0 ||
		unlzss(output, 0, VM_MEMORY_SIZE) == 0)
	{
		fprintf(stderr, "out-of-range source pointer accepted\n");
		return 1;
	}

	printf("ok: out-of-range source pointers rejected\n");

	/* The memory readers must not form offset+size in signed int;
	 * INT_MAX used to overflow before the range check. */
	memory[VM_MEMORY_SIZE - 4] = 0x12;
	memory[VM_MEMORY_SIZE - 3] = 0x34;
	memory[VM_MEMORY_SIZE - 2] = 0x56;
	memory[VM_MEMORY_SIZE - 1] = 0x78;
	if (get_word(VM_MEMORY_SIZE - 2) != 0x5678 ||
		get_long(VM_MEMORY_SIZE - 4) != 0x12345678UL ||
		get_word(VM_MEMORY_SIZE - 1) != 0 ||
		get_long(VM_MEMORY_SIZE - 3) != 0 ||
		get_word(INT_MAX) != 0 ||
		get_long(INT_MAX) != 0)
	{
		fprintf(stderr, "memory reader bounds check failed\n");
		return 1;
	}

	printf("ok: memory reader bounds checks\n");
	return 0;
}
