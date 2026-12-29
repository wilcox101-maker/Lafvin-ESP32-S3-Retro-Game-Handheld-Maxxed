// No panel. The picture the panel would have received is kept in memory instead (RGB565, the
// panel's byte order), so that a test can check or print it: rg_display_capture().
static uint16_t lcd_buffer[LCD_BUFFER_LENGTH];
static uint16_t *lcd_capture;
static int cap_left, cap_top, cap_width, cap_height, cap_cursor;

static void lcd_init(void)
{
    lcd_capture = calloc(RG_SCREEN_WIDTH * RG_SCREEN_HEIGHT, 2);
}

static void lcd_deinit(void)
{
}

static void lcd_set_rotation(int rotation)
{
}

static void lcd_set_backlight(float percent)
{
}

static void lcd_set_window(int left, int top, int width, int height)
{
    cap_left = left, cap_top = top, cap_width = width, cap_height = height, cap_cursor = 0;
}

static inline uint16_t *lcd_get_buffer(size_t length)
{
    return lcd_buffer;
}

static inline void lcd_send_buffer(uint16_t *buffer, size_t length)
{
    for (size_t i = 0; i < length && lcd_capture && cap_width > 0; ++i, ++cap_cursor)
    {
        int x = cap_left + cap_cursor % cap_width, y = cap_top + cap_cursor / cap_width;
        if (x < RG_SCREEN_WIDTH && y < RG_SCREEN_HEIGHT && y < cap_top + cap_height)
            lcd_capture[y * RG_SCREEN_WIDTH + x] = buffer[i];
    }
}

static void lcd_sync(void)
{
}

const uint16_t *rg_display_capture(void)
{
    return lcd_capture;
}

const rg_display_driver_t rg_display_driver_dummy = {
    .name = "dummy",
};
