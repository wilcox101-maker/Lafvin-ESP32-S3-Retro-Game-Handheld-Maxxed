// Which button of the kit is which button of the SNES. Checked on a PC by tools/tests/test_snes_buttons.c.
#pragma once

typedef struct
{
	char name[16];
	struct {
		uint16_t snes_mask;
		uint16_t local_mask;
		uint16_t mod_mask;
	} keys[16];
} keymap_t;

// The settings keep the number of the set: new sets go at the end
static const keymap_t KEYMAPS[] = {
	{"Type A", {
		{SNES_PAD_A, RG_KEY_A, 0},
		{SNES_PAD_B, RG_KEY_B, 0},
		{SNES_PAD_X, RG_KEY_START, 0},
		{SNES_PAD_Y, RG_KEY_SELECT, 0},
		{SNES_PAD_L, RG_KEY_B, RG_KEY_MENU},
		{SNES_PAD_R, RG_KEY_A, RG_KEY_MENU},
		{SNES_PAD_START, RG_KEY_START, RG_KEY_MENU},
		{SNES_PAD_SELECT, RG_KEY_SELECT, RG_KEY_MENU},
		{SNES_PAD_UP, RG_KEY_UP, 0},
		{SNES_PAD_DOWN, RG_KEY_DOWN, 0},
		{SNES_PAD_LEFT, RG_KEY_LEFT, 0},
		{SNES_PAD_RIGHT, RG_KEY_RIGHT, 0},
	}},
	{"Type B", {
		{SNES_PAD_A, RG_KEY_START, 0},
		{SNES_PAD_B, RG_KEY_A, 0},
		{SNES_PAD_X, RG_KEY_SELECT, 0},
		{SNES_PAD_Y, RG_KEY_B, 0},
		{SNES_PAD_L, RG_KEY_B, RG_KEY_MENU},
		{SNES_PAD_R, RG_KEY_A, RG_KEY_MENU},
		{SNES_PAD_START, RG_KEY_START, RG_KEY_MENU},
		{SNES_PAD_SELECT, RG_KEY_SELECT, RG_KEY_MENU},
		{SNES_PAD_UP, RG_KEY_UP, 0},
		{SNES_PAD_DOWN, RG_KEY_DOWN, 0},
		{SNES_PAD_LEFT, RG_KEY_LEFT, 0},
		{SNES_PAD_RIGHT, RG_KEY_RIGHT, 0},
	}},
	{"Type C", {
		{SNES_PAD_A, RG_KEY_A, 0},
		{SNES_PAD_B, RG_KEY_B, 0},
		{SNES_PAD_X, 0, 0},
		{SNES_PAD_Y, 0, 0},
		{SNES_PAD_L, 0, 0},
		{SNES_PAD_R, 0, 0},
		{SNES_PAD_START, RG_KEY_START, 0},
		{SNES_PAD_SELECT, RG_KEY_SELECT, 0},
		{SNES_PAD_UP, RG_KEY_UP, 0},
		{SNES_PAD_DOWN, RG_KEY_DOWN, 0},
		{SNES_PAD_LEFT, RG_KEY_LEFT, 0},
		{SNES_PAD_RIGHT, RG_KEY_RIGHT, 0},
	}},
	{"Type D", { // Start starts, and the two buttons most games jump and shoot with lie side by side
		{SNES_PAD_B, RG_KEY_A, 0},
		{SNES_PAD_Y, RG_KEY_B, 0},
		{SNES_PAD_START, RG_KEY_START, 0},
		{SNES_PAD_A, RG_KEY_SELECT, 0},
		{SNES_PAD_R, RG_KEY_A, RG_KEY_MENU},
		{SNES_PAD_L, RG_KEY_B, RG_KEY_MENU},
		{SNES_PAD_SELECT, RG_KEY_START, RG_KEY_MENU},
		{SNES_PAD_X, RG_KEY_SELECT, RG_KEY_MENU},
		{SNES_PAD_UP, RG_KEY_UP, 0},
		{SNES_PAD_DOWN, RG_KEY_DOWN, 0},
		{SNES_PAD_LEFT, RG_KEY_LEFT, 0},
		{SNES_PAD_RIGHT, RG_KEY_RIGHT, 0},
	}},
};

static const size_t KEYMAPS_COUNT = (sizeof(KEYMAPS) / sizeof(keymap_t));

#define KEYMAP_DEFAULT 3

// A button pressed together with MENU is only that combination, and stays it until it is let go: without this
// MENU+START would send the plain START too, at once or when MENU is let go first.
static int read_buttons(const keymap_t *map, uint32_t joystick)
{
	static uint32_t combined;
	int buttons = 0;

	combined &= joystick;
	for (size_t i = 0; i < sizeof(map->keys) / sizeof(map->keys[0]); ++i)
	{
		uint32_t bitmask = map->keys[i].local_mask | map->keys[i].mod_mask;
		if (map->keys[i].mod_mask && bitmask == (joystick & bitmask))
		{
			buttons |= map->keys[i].snes_mask;
			combined |= map->keys[i].local_mask;
		}
	}
	for (size_t i = 0; i < sizeof(map->keys) / sizeof(map->keys[0]); ++i)
	{
		uint32_t bitmask = map->keys[i].local_mask;
		if (bitmask && !map->keys[i].mod_mask && !(bitmask & combined) && bitmask == (joystick & bitmask))
			buttons |= map->keys[i].snes_mask;
	}

	return buttons;
}

// What a button of the kit is in this set, alone (mod 0) or with MENU held; NULL if nothing
static const char *button_name(const keymap_t *map, uint32_t local, uint32_t mod)
{
	static const char *const NAMES[] = {"B", "Y", "Select", "Start", "", "", "", "", "A", "X", "L", "R"};
	for (size_t i = 0; i < sizeof(map->keys) / sizeof(map->keys[0]); ++i)
	{
		if (map->keys[i].local_mask == local && map->keys[i].mod_mask == mod)
			return NAMES[__builtin_ctz(map->keys[i].snes_mask)];
	}
	return NULL;
}

static void describe_buttons(const keymap_t *map, char *text, size_t size)
{
	static const struct {uint32_t key; const char *name;} KEYS[] = {
		{RG_KEY_A, "A"}, {RG_KEY_B, "B"}, {RG_KEY_START, "START"}, {RG_KEY_SELECT, "SELECT"},
	};
	bool second_set = button_name(map, RG_KEY_A, RG_KEY_MENU) != NULL;
	size_t used = snprintf(text, size, "Kit button = SNES button.\n%s\n",
		second_set ? "Hold MENU to reach the others.\n" : "");
	for (size_t i = 0; i < sizeof(KEYS) / sizeof(KEYS[0]) && used < size; ++i)
	{
		const char *plain = button_name(map, KEYS[i].key, 0), *held = button_name(map, KEYS[i].key, RG_KEY_MENU);
		used += snprintf(text + used, size - used, held ? "%s = %s, with MENU: %s\n" : "%s = %s\n",
			KEYS[i].name, plain ? plain : "-", held);
	}
	if (used < size)
		snprintf(text + used, size - used, "\nTo change them: OPTION > Controls");
}
