#pragma once
#include "gdrv.h"
#include "zdrv.h"

// What stands around the table: the game's pictures leave that part of the screen black, so on the kit the table seemed
// to float. Drawn once, when the table loads; after that it is just part of the pictures the engine copies anyway.
class surround
{
public:
	// The whole screen's surround, for the parts the table picture does not cover; null when there is none
	static gdrv_bitmap8* picture;

	// Call with the panel already in "screen" and before the table's sprite is made: fills the empty part of "table"
	static void draw(gdrv_bitmap8* screen, gdrv_bitmap8* table, zmap_header_type* table_depth);
	// The colour at a place in the game's 600 x 416 picture, or just above or below it
	static ColorRgba colour(int x, int y);
};
