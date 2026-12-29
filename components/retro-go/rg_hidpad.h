#pragma once
// HID report descriptor reader for game controllers (no hardware dependencies).
// Finds where the direction pad, the left stick and the buttons sit in each input
// report, following the USB HID 1.11 specification, section 6.2.2 (report descriptor)
// and the HID Usage Tables (Generic Desktop page 0x01, Button page 0x09).

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define RG_HIDPAD_MAX_REPORTS 4
#define RG_HIDPAD_MAX_BUTTONS 32

#define RG_HIDPAD_UP    (1 << 0)
#define RG_HIDPAD_RIGHT (1 << 1)
#define RG_HIDPAD_DOWN  (1 << 2)
#define RG_HIDPAD_LEFT  (1 << 3)

typedef struct
{
    uint16_t offset; // in bits from the start of the report data (after the report id)
    uint8_t size;    // in bits, 0 = field not present
    int32_t min, max;
} rg_hidpad_field_t;

typedef struct
{
    uint8_t id; // 0 = the device does not use report ids
    uint16_t bits;
    rg_hidpad_field_t x, y, hat;
    rg_hidpad_field_t dpad[4]; // up, right, down, left as single bits
    uint16_t button[RG_HIDPAD_MAX_BUTTONS]; // bit offset + 1, 0 = not present
    uint8_t num_buttons;
} rg_hidpad_report_t;

typedef struct
{
    rg_hidpad_report_t reports[RG_HIDPAD_MAX_REPORTS];
    int count;
} rg_hidpad_map_t;

typedef struct
{
    uint8_t dirs;     // RG_HIDPAD_UP ...
    uint32_t buttons; // bit n = HID button n + 1
} rg_hidpad_state_t;

// Returns the number of useful input reports found (0 = not a game controller we can read)
int rg_hidpad_parse(const uint8_t *desc, size_t len, rg_hidpad_map_t *map);
// data is the report without its id byte. Returns false if no layout is known for this id.
bool rg_hidpad_decode(const rg_hidpad_map_t *map, uint8_t report_id, const uint8_t *data, size_t len, rg_hidpad_state_t *out);
