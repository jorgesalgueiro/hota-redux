/*
 * Heart of The Alien: Backdrop decoder
 * Copyright (c) 2004-2005 Gil Megidish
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
#include <stdlib.h>
#include <assert.h>
#include <string.h>
#include "vm.h"
#include "debug.h"
#include "lzss.h"

/* 'room' is the prefix given to data files on the iso9660. */

/** Unpacks a backdrop
    @param out    framebuffer to render onto
    @param entry  backdrop index

    Merely a wrapper to the lzss decoder
*/
int unpack_room(void *out, int entry)
{
	int d0, a2, a3;
	int resources;

	resources = get_long(0xf908);

	if (resources <= 0 || resources > VM_MEMORY_SIZE - 2)
	{
		LOG(("unpack_room: invalid resource table 0x%x\n", resources));
		return -1;
	}

	if (entry < 0 || entry >= get_word(resources))
	{
		LOG(("unpack_room: entry %d out of range\n", entry));
		return -1;
	}

	a3 = resources + 2 + (entry << 2);
	if (a3 < 0 || a3 > VM_MEMORY_SIZE - 4)
	{
		LOG(("unpack_room: resource entry %d out of range\n", entry));
		return -1;
	}

	d0 = get_long(a3);
	if (d0 <= 0 || d0 > VM_MEMORY_SIZE - 8)
	{
		LOG(("unpack_room: invalid backdrop offset 0x%x\n", d0));
		return -1;
	}

	a2 = get_long(d0);
	a3 = get_long(d0 + 4);

	return unlzss(out, a2, a3);
}

