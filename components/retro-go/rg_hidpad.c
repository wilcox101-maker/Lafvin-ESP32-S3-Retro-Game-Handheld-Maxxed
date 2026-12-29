#include "rg_hidpad.h"
#include <string.h>

static int32_t item_signed(const uint8_t *p, int size)
{
    switch (size)
    {
    case 1: return (int8_t)p[0];
    case 2: return (int16_t)(p[0] | (p[1] << 8));
    case 4: return (int32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24));
    default: return 0;
    }
}

static uint32_t item_unsigned(const uint8_t *p, int size)
{
    uint32_t value = 0;
    for (int i = 0; i < size; i++)
        value |= (uint32_t)p[i] << (8 * i);
    return value;
}

static rg_hidpad_report_t *get_report(rg_hidpad_map_t *map, uint16_t *bits, uint8_t id, bool create)
{
    for (int i = 0; i < map->count; i++)
        if (map->reports[i].id == id)
            return &map->reports[i];
    if (!create || map->count >= RG_HIDPAD_MAX_REPORTS)
        return NULL;
    rg_hidpad_report_t *report = &map->reports[map->count];
    memset(report, 0, sizeof(*report));
    report->id = id;
    bits[map->count++] = 0;
    return report;
}

int rg_hidpad_parse(const uint8_t *desc, size_t len, rg_hidpad_map_t *map)
{
    // Global items (HID 1.11 6.2.2.7), with a small stack for Push/Pop
    struct globals
    {
        uint16_t usage_page;
        int32_t logical_min, logical_max;
        uint32_t logical_max_raw;
        uint8_t report_size, report_id;
        uint16_t report_count;
    } g = {0}, stack[4];
    int stack_depth = 0;
    // Local items (6.2.2.8), cleared after every main item
    uint32_t usages[32];
    int num_usages = 0;
    uint32_t usage_min = 0, usage_max = 0;
    bool have_range = false;
    uint16_t bits[RG_HIDPAD_MAX_REPORTS] = {0};
    // Reports we could not store still need their bits counted, so keep one spare counter
    uint16_t spare_bits = 0;
    uint8_t spare_id = 0;

    memset(map, 0, sizeof(*map));

    for (size_t pos = 0; pos < len;)
    {
        uint8_t prefix = desc[pos++];
        if (prefix == 0xFE) // long item: size byte, tag byte, data
        {
            if (pos + 2 > len)
                break;
            pos += 2 + desc[pos];
            continue;
        }
        int size = prefix & 3;
        if (size == 3)
            size = 4;
        if (pos + size > len)
            break;
        const uint8_t *data = &desc[pos];
        pos += size;

        switch (prefix & 0xFC)
        {
        case 0x04: g.usage_page = item_unsigned(data, size); break;
        case 0x14: g.logical_min = item_signed(data, size); break;
        case 0x24:
            g.logical_max = item_signed(data, size);
            g.logical_max_raw = item_unsigned(data, size);
            break;
        case 0x74: g.report_size = item_unsigned(data, size); break;
        case 0x84: g.report_id = item_unsigned(data, size); break;
        case 0x94: g.report_count = item_unsigned(data, size); break;
        case 0xA4:
            if (stack_depth < 4)
                stack[stack_depth++] = g;
            break;
        case 0xB4:
            if (stack_depth > 0)
                g = stack[--stack_depth];
            break;
        case 0x08: // Usage; four bytes carry the page in the upper half (6.2.2.8)
            if (num_usages < 32)
                usages[num_usages++] = size == 4 ? item_unsigned(data, 4) : ((uint32_t)g.usage_page << 16) | item_unsigned(data, size);
            break;
        case 0x18:
            usage_min = size == 4 ? item_unsigned(data, 4) : ((uint32_t)g.usage_page << 16) | item_unsigned(data, size);
            have_range = true;
            break;
        case 0x28:
            usage_max = size == 4 ? item_unsigned(data, 4) : ((uint32_t)g.usage_page << 16) | item_unsigned(data, size);
            have_range = true;
            break;
        case 0x80: // Input
        {
            uint32_t flags = item_unsigned(data, size);
            rg_hidpad_report_t *report = get_report(map, bits, g.report_id, true);
            uint16_t *offset = report ? &bits[report - map->reports] : &spare_bits;
            if (!report && spare_id != g.report_id)
            {
                spare_id = g.report_id;
                spare_bits = 0;
            }
            // Only data (bit 0 clear) that is a variable (bit 1 set), not an array
            bool usable = report && !(flags & 1) && (flags & 2) && g.report_size > 0 && g.report_size <= 32;
            for (int i = 0; usable && i < g.report_count; i++)
            {
                uint32_t usage = 0;
                if (num_usages > 0)
                    usage = usages[i < num_usages ? i : num_usages - 1];
                else if (have_range)
                    usage = usage_min + i <= usage_max ? usage_min + i : usage_max;
                else
                    break;
                // A maximum below the minimum means the maximum was meant as unsigned
                int32_t max = g.logical_max < g.logical_min ? (int32_t)(g.logical_max_raw & 0x7FFFFFFF) : g.logical_max;
                rg_hidpad_field_t field = {*offset + i * g.report_size, g.report_size, g.logical_min, max};
                uint16_t page = usage >> 16, id = usage & 0xFFFF;
                if (page == 0x01 && id == 0x30 && !report->x.size)
                    report->x = field;
                else if (page == 0x01 && id == 0x31 && !report->y.size)
                    report->y = field;
                else if (page == 0x01 && id == 0x39 && !report->hat.size)
                    report->hat = field;
                else if (page == 0x01 && id >= 0x90 && id <= 0x93) // D-pad up, down, right, left
                    report->dpad[(const uint8_t[]){0, 2, 1, 3}[id - 0x90]] = field;
                else if (page == 0x09 && id >= 1 && id <= RG_HIDPAD_MAX_BUTTONS && g.report_size == 1)
                {
                    report->button[id - 1] = field.offset + 1;
                    if (id > report->num_buttons)
                        report->num_buttons = id;
                }
            }
            *offset += g.report_size * g.report_count;
            if (report)
                report->bits = *offset;
        }
        // fall through
        case 0x90: // Output
        case 0xB0: // Feature
        case 0xA0: // Collection
        case 0xC0: // End collection
            num_usages = 0;
            have_range = false;
            usage_min = usage_max = 0;
            break;
        }
    }

    // Keep only the reports that carry something a game can use
    int kept = 0;
    for (int i = 0; i < map->count; i++)
    {
        rg_hidpad_report_t *r = &map->reports[i];
        bool dpad = r->dpad[0].size || r->dpad[1].size || r->dpad[2].size || r->dpad[3].size;
        if (r->num_buttons > 0 && (r->hat.size || dpad || (r->x.size && r->y.size)))
            map->reports[kept++] = *r;
    }
    map->count = kept;
    return kept;
}

static bool read_field(const rg_hidpad_field_t *f, const uint8_t *data, size_t len, int32_t *out)
{
    if (!f->size || (size_t)(f->offset + f->size) > len * 8)
        return false;
    uint32_t value = 0;
    for (int i = 0; i < f->size; i++)
    {
        int bit = f->offset + i;
        value |= (uint32_t)((data[bit / 8] >> (bit % 8)) & 1) << i; // little endian, 8.4 of HID 1.11
    }
    if (f->min < 0 && f->size < 32 && (value & (1u << (f->size - 1)))) // sign extend
        value |= ~0u << f->size;
    *out = (int32_t)value;
    return true;
}

bool rg_hidpad_decode(const rg_hidpad_map_t *map, uint8_t report_id, const uint8_t *data, size_t len, rg_hidpad_state_t *out)
{
    const rg_hidpad_report_t *r = NULL;
    for (int i = 0; i < map->count; i++)
        if (map->reports[i].id == report_id)
            r = &map->reports[i];
    if (!r)
        return false;

    int32_t value;
    out->dirs = 0;
    out->buttons = 0;

    // Hat switch: counts clockwise from north in 45 degree steps; anything else is centred
    if (read_field(&r->hat, data, len, &value))
    {
        static const uint8_t hat_dirs[8] = {
            RG_HIDPAD_UP, RG_HIDPAD_UP | RG_HIDPAD_RIGHT, RG_HIDPAD_RIGHT, RG_HIDPAD_RIGHT | RG_HIDPAD_DOWN,
            RG_HIDPAD_DOWN, RG_HIDPAD_DOWN | RG_HIDPAD_LEFT, RG_HIDPAD_LEFT, RG_HIDPAD_LEFT | RG_HIDPAD_UP};
        int64_t step = (int64_t)value - r->hat.min;
        if (r->hat.max - r->hat.min == 7 && step >= 0 && step <= 7)
            out->dirs |= hat_dirs[step];
    }
    for (int i = 0; i < 4; i++)
        if (read_field(&r->dpad[i], data, len, &value) && value)
            out->dirs |= 1 << i;
    // Left stick: outer quarter of the travel on each side counts as a direction
    if (read_field(&r->x, data, len, &value) && r->x.max > r->x.min)
    {
        int64_t quarter = ((int64_t)r->x.max - r->x.min) / 4;
        if (value <= r->x.min + quarter)
            out->dirs |= RG_HIDPAD_LEFT;
        else if (value >= r->x.max - quarter)
            out->dirs |= RG_HIDPAD_RIGHT;
    }
    if (read_field(&r->y, data, len, &value) && r->y.max > r->y.min)
    {
        int64_t quarter = ((int64_t)r->y.max - r->y.min) / 4;
        if (value <= r->y.min + quarter)
            out->dirs |= RG_HIDPAD_UP;
        else if (value >= r->y.max - quarter)
            out->dirs |= RG_HIDPAD_DOWN;
    }
    for (int i = 0; i < r->num_buttons; i++)
    {
        int bit = r->button[i] - 1;
        if (bit >= 0 && (size_t)bit < len * 8 && ((data[bit / 8] >> (bit % 8)) & 1))
            out->buttons |= 1u << i;
    }
    return true;
}
