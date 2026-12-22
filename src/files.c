/*
 * Heart of The Alien: Files/ISO handling
 * Copyright (c) 2004-2005 Gil Megidish
 * Copyright (c) 2016-2026 carstene1ns
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Library General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "debug.h"
#include "client.h"
#include "files.h"
#include "platform.h"

// default iso name
const char *DEFAULT_ISO_PREFIX = "Heart Of The Alien (U)";

typedef struct file_offset_s
{
	char *filename;
	int offset;
	int size;
} file_offset_t;

static file_offset_t file_offsets[] = 
{
	{"END1.BIN", 0x510800, 0x69800},
	{"END2.BIN", 0x57a000, 0x69800},
	{"END3.BIN", 0x5e3800, 0x69800},
	{"END4.BIN", 0x64d000, 0x69800},
	{"GAME2.BIN", 0x21d000, 0x64000},
	{"INTRO1.BIN", 0x77000, 0x69800},
	{"INTRO2.BIN", 0xe0800, 0x69800},
	{"INTRO3.BIN", 0x14a000, 0x69800},
	{"INTRO4.BIN", 0x1b3800, 0x69800},
	{"MAKE2MB.BIN", 0x721000, 0x6a800},     /* contains animation! */
	{"MID2.BIN", 0x78b800, 0x69800},
	{"ROOMS1.BIN", 0x8ca800, 0x5a800},
	{"ROOMS2.BIN", 0x281000, 0x5a800},
	{"ROOMS3.BIN", 0x2db800, 0x5a800},
	{"ROOMS4.BIN", 0x336000, 0x5a800},
	{"ROOMS5.BIN", 0x390800, 0x5a800},
	{"ROOMS6.BIN", 0x815800, 0x5a800},
	{"ROOMS7.BIN", 0x3eb000, 0x2743a},
	{"ROOMS8.BIN", 0x870000, 0x5a800}
};

static int get_file_info(const char *filename, int *offset, int *size)
{
	int p, elements;

	elements = sizeof(file_offsets) / sizeof(file_offsets[0]);
	for (p=0; p<elements; p++)
	{
		if (strcmp(file_offsets[p].filename, filename) == 0)
		{
			/* found file */
			*offset = file_offsets[p].offset;
			*size = file_offsets[p].size;
			return 0;
		}
	}

	return -1;
}

/** Builds the ISO path from the configured prefix (or the default one)
    @returns 0 on success, -1 if the path does not fit in the buffer
*/
static int get_iso_path(char *archive, size_t archive_size)
{
	const char *prefix;
	int len;

	prefix = (cls.iso_prefix != NULL) ? cls.iso_prefix : DEFAULT_ISO_PREFIX;
	len = snprintf(archive, archive_size, "%s.iso", prefix);
	if (len < 0 || (size_t)len >= archive_size)
	{
		LOG(("ISO path is too long: %s\n", prefix));
		return -1;
	}

	return 0;
}

/** Returns non-zero if the prefix is a plain name (no directory part)
*/
static int is_plain_prefix(const char *prefix)
{
	return strchr(prefix, '/') == NULL && strchr(prefix, '\\') == NULL;
}

static int read_file_internal(const char *filename, int size, int offset, void *out)
{
	FILE *fp = hota_fopen(filename, "rb");
	if (fp == NULL)
	{
		LOG(("read_file: error opening file %s\n", filename));
		return -1;
	}

	if (fseek(fp, offset, SEEK_SET) != 0)
	{
		fclose(fp);
		LOG(("read_file: error seeking in file %s to offset 0x%x\n",
			filename, offset));
		return -1;
	}

	if (fread(out, size, 1, fp) != 1)
	{
		fclose(fp);
		LOG(("read_file: error reading file %s: %d bytes from offset 0x%x\n",
			filename, size, offset));
		return -1;
	}

	fclose(fp);
	return 0;
}

int read_file(const char *filename, void *out)
{
	/* get file info */
	int size, offset;
	char archive[512];
	const char *prefix;

	if (get_file_info(filename, &offset, &size) < 0)
	{
		/* not a known file */
		LOG(("read_file: %s not known\n", filename));
		return -1;
	}

	if (!cls.use_iso && hota_file_readable(filename))
	{
		/* if loose file exists, prefer it */
		LOG(("using %s file directly\n", filename));
		if (read_file_internal(filename, size, 0, out) == 0)
		{
			return 0;
		}

		LOG(("loose %s file could not be read, trying ISO\n", filename));
	}

	/* Use the ISO (or fall back to it automatically when no loose files
	 * are present, which is the layout of the distributed game data). */
	if (get_iso_path(archive, sizeof(archive)) == 0)
	{
		if (hota_file_readable(archive))
		{
			LOG(("reading %s file from iso %s\n", filename, archive));
			if (read_file_internal(archive, size, offset, out) == 0)
			{
				return 0;
			}
			LOG(("iso %s could not be read, trying alternate locations\n",
				archive));
		}

		/* Some distributions keep the ISO inside a folder named after
		 * the prefix (e.g. "Heart Of The Alien (U)/....iso"). */
		prefix = (cls.iso_prefix != NULL) ? cls.iso_prefix : DEFAULT_ISO_PREFIX;
		if (is_plain_prefix(prefix))
		{
			int len = snprintf(archive, sizeof(archive), "%s/%s.iso",
				prefix, prefix);
			if (len > 0 && (size_t)len < sizeof(archive) &&
				hota_file_readable(archive))
			{
				LOG(("reading %s file from iso %s\n", filename, archive));
				if (read_file_internal(archive, size, offset, out) == 0)
				{
					return 0;
				}
				LOG(("iso %s could not be read, trying loose files\n",
					archive));
			}
		}
	}

	/* Last resort: loose file even when --iso was requested. */
	if (cls.use_iso && hota_file_readable(filename))
	{
		LOG(("using %s file directly\n", filename));
		return read_file_internal(filename, size, 0, out);
	}

	/* not found */
	LOG(("read_file: %s not found\n", filename));
	return -1;
}
