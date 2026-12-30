/*
 * p8_emu.c
 *
 *  Created on: Dec 13, 2023
 *      Author: bbaker
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <assert.h>
#include "strtcpy.h"
#include "p8_audio.h"
#include "p8_dialog.h"
#include "p8_emu.h"
#include "p8_input.h"
#include "p8_lua.h"
#include "p8_lua_helper.h"
#include "p8_overlay_helper.h"
#include "p8_parser.h"
#include "p8_pause_menu.h"


static int p8_main_loop(void);
static void p8_reset_cart_and_screen(void);

uint8_t *m_memory = NULL;
uint8_t *m_cart_memory = NULL;
uint8_t *m_temp_cart_memory = NULL;
uint8_t *m_cart_label = NULL;
uint8_t *m_temp_cart_label = NULL;
uint8_t *m_overlay_memory = NULL;
uint8_t *m_file_buffer = NULL;
uint8_t *m_decompression_buffer = NULL;
char    *m_lua_script  = NULL;
char    *m_temp_lua_script  = NULL;

unsigned m_fps = 30;
unsigned m_actual_fps = 0;
unsigned m_frames = 0;
bool m_no_frame_delay = false;
bool m_no_frame_skip = false;

p8_clock_t m_start_time;

static jmp_buf jmpbuf_restart;
static bool restart;
static bool cart_running = false;
static bool lua_running = false;
static bool quit_requested = false;
static bool in_main_loop = false;

char m_current_cart_dir[PATH_MAX];
char m_current_cart_file_name[PATH_MAX];
char m_real_current_cart_file_name[PATH_MAX];
char m_breadcrumb[256];
char m_breadcrumb_cart_file_name[PATH_MAX];
char m_bbs_cart_id[256];
char m_param_string[256];
char m_clipboard[1024];

static bool skip_main_loop_if_no_callbacks = false;



static char cartdata_path[PATH_MAX];
static uint8_t cartdata_saved[MEMORY_CARTDATA_SIZE]; // what the file holds
static bool cartdata_needs_flush = false;
static p8_clock_t cartdata_time;

static int m_initialized = 0;

const uint8_t io_icon[32] = {
    0x00, 0x77, 0x77, 0x77,
    0x00, 0x17, 0x11, 0x71,
    0x00, 0x17, 0x77, 0x71,
    0x00, 0x17, 0x77, 0x71,
    0x00, 0x17, 0x11, 0x71,
    0x00, 0x77, 0x77, 0x77,
    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
};

p8_clock_t p8_clock(void)
{
    return p8_port_timer();
}

unsigned p8_clock_ms(p8_clock_t clocks)
{
    return clocks / UINT64_C(1000);
}

p8_clock_t p8_clock_delta(p8_clock_t start, p8_clock_t end)
{
    return end - start;
}

int p8_init()
{
    assert(!m_initialized);

    srand((unsigned int)time(NULL));


    m_memory = (uint8_t *)p8_port_alloc_ram(MEMORY_SIZE);
    m_cart_memory = (uint8_t *)malloc(CART_MEMORY_SIZE);
    m_temp_cart_memory = (uint8_t *)malloc(CART_MEMORY_SIZE);
    m_cart_label = (uint8_t *)malloc(CART_LABEL_SIZE);
    m_temp_cart_label = (uint8_t *)malloc(CART_LABEL_SIZE);
    m_overlay_memory = (uint8_t *)malloc(MEMORY_SCREEN_SIZE);
    m_file_buffer = (uint8_t *)malloc(FILE_BUFFER_SIZE);
    m_decompression_buffer = (uint8_t *)malloc(DECOMPRESSION_BUFFER_SIZE);
    m_lua_script  = (char *)malloc(LUA_SCRIPT_SIZE);
    m_temp_lua_script  = (char *)malloc(LUA_SCRIPT_SIZE);

    if (!m_memory || !m_cart_memory || !m_temp_cart_memory || !m_cart_label || !m_temp_cart_label || !m_overlay_memory || !m_file_buffer || !m_decompression_buffer || !m_lua_script || !m_temp_lua_script) {
        fputs("Out of memory\n", stderr);
        free(m_memory);
        free(m_cart_memory);
        free(m_temp_cart_memory);
        free(m_cart_label);
        free(m_temp_cart_label);
        free(m_overlay_memory);
        free(m_file_buffer);
        free(m_decompression_buffer);
        free(m_lua_script);
        free(m_temp_lua_script);
        m_memory = NULL;
        m_cart_memory = NULL;
        m_temp_cart_memory = NULL;
        m_cart_label = NULL;
        m_temp_cart_label = NULL;
        m_overlay_memory = NULL;
        m_file_buffer = NULL;
        m_decompression_buffer = NULL;
        m_lua_script = NULL;
        m_temp_lua_script = NULL;
        return 1;
    }

    memset(m_memory, 0, MEMORY_SIZE);
    memset(m_cart_memory, 0, CART_MEMORY_SIZE);
    memset(m_cart_label, 0, CART_LABEL_SIZE);
    memset(m_overlay_memory, (OVERLAY_TRANSPARENT_COLOR << 4) | OVERLAY_TRANSPARENT_COLOR, MEMORY_SCREEN_SIZE);
    m_lua_script[0] = '\0';
    m_real_current_cart_file_name[0] = '\0';
    m_breadcrumb_cart_file_name[0] = '\0';
    m_breadcrumb[0] = '\0';

    audio_init();

    p8_init_input();

    int ret = lua_load_api();
    if (ret != 0)
        return ret;

    m_initialized = 1;

    return 0;
}

static void p8_wait_for_any_key(void)
{
    int x, y;
    cursor_get(&x, &y);
    y = scroll(y, GLYPH_HEIGHT);
    draw_simple_text("press any key...", 0, y, 7);
    cursor_set(0, y + GLYPH_HEIGHT, -1);
    p8_flip();
    while (!p8_is_quit_requested()) {
        p8_flip();
        if (m_buttonsp[0])
            break;
    }
}

int p8_load(const char *file_name, const char *param, const char *bbs_cart_id, const char *breadcrumb)
{
    assert(m_initialized);

    p8_show_io_icon(true);

    printf("Loading %s\n", file_name);
    memset(m_temp_cart_memory, 0, CART_MEMORY_SIZE);
    memset(m_temp_cart_label, 0, CART_LABEL_SIZE);
    if (parse_cart_file(file_name, m_temp_cart_memory, m_file_buffer, m_decompression_buffer, m_lua_script, m_temp_cart_label) != 0) {
        p8_show_io_icon(false);
        return -1;
    }

    memcpy(m_cart_memory, m_temp_cart_memory, CART_MEMORY_SIZE);
    memcpy(m_cart_label, m_temp_cart_label, CART_LABEL_SIZE);
    strtcpy(m_param_string, param ? param : "", sizeof(m_param_string));
    strtcpy(m_breadcrumb, breadcrumb ? breadcrumb : "", sizeof(m_breadcrumb));
    strtcpy(m_breadcrumb_cart_file_name, m_real_current_cart_file_name, sizeof(m_breadcrumb_cart_file_name));

    strtcpy(m_real_current_cart_file_name, file_name, sizeof(m_real_current_cart_file_name));
    if (bbs_cart_id) {
        m_current_cart_file_name[0] = '\0';
    } else {
        strtcpy(m_current_cart_file_name, file_name, sizeof(m_current_cart_file_name));
        const char *last_slash = strrchr(file_name, '/');
        if (last_slash) {
            size_t dir_len = last_slash - file_name;
            if (dir_len >= sizeof(m_current_cart_dir))
                dir_len = sizeof(m_current_cart_dir) - 1;
            memcpy(m_current_cart_dir, file_name, dir_len);
            m_current_cart_dir[dir_len] = '\0';
        } else {
            strtcpy(m_current_cart_dir, ".", sizeof(m_current_cart_dir));
        }
    }

    if (!cart_running)
        p8_reset_cart();

    p8_show_io_icon(false);
    return 0;
}

int p8_load_ram(uint8_t *buffer, int size)
{
    assert(m_initialized);

    p8_show_io_icon(true);

    memset(m_cart_label, 0, CART_LABEL_SIZE);
    int ret = parse_cart_ram(buffer, size, m_cart_memory, m_decompression_buffer, m_lua_script, m_cart_label);

    p8_show_io_icon(false);
    return ret;
}

int p8_run(void)
{
    assert(m_initialized);
    assert(m_lua_script);

    if (lua_running) {
        restart = true;
        longjmp(jmpbuf_restart, 1);
    } else if (cart_running) {
        p8_restart();
        // should not be reachable
        abort();
    }

    if (setjmp(jmpbuf_restart)) {
        cart_running = false;
        if (!restart) {
            p8_reset_cart_and_screen();
            return 0;
        }
        restart = false;
    }
    assert(!lua_running && !cart_running);

    p8_reset_cart_and_screen();

    cart_running = true;
    m_start_time = p8_clock();

    int ret = lua_init_script(m_current_cart_file_name, m_lua_script);
    if (ret != 0) {
        cart_running = false;
        return ret;
    }

    ret = lua_init();
    if (ret != 0) {
        cart_running = false;
        return ret;
    }

    if (lua_has_main_loop_callbacks()) {
        ret = p8_main_loop();
        if (ret != 0) {
            cart_running = false;
            return ret;
        }
    } else if (!skip_main_loop_if_no_callbacks) {
        p8_wait_for_any_key();
    }

    cart_running = false;

    p8_reset_cart_and_screen();

    return 0;
}

int p8_shutdown()
{
    if (!m_initialized)
        return 0;

    audio_close();

    lua_shutdown_api();

    p8_close_cartdata();


    free(m_cart_memory);
    free(m_temp_cart_memory);
    free(m_cart_label);
    free(m_temp_cart_label);
    free(m_memory);
    free(m_overlay_memory);
    free(m_file_buffer);
    free(m_decompression_buffer);
    free(m_lua_script);
    free(m_temp_lua_script);
    m_cart_memory = NULL;
    m_temp_cart_memory = NULL;
    m_cart_label = NULL;
    m_temp_cart_label = NULL;
    m_memory = NULL;
    m_overlay_memory = NULL;
    m_file_buffer = NULL;
    m_decompression_buffer = NULL;
    m_lua_script = NULL;
    m_temp_lua_script = NULL;

    m_initialized = 0;

    return 0;
}


static void p8_post_flip(void)
{
    if (cartdata_needs_flush && p8_clock_delta(cartdata_time, p8_clock()) > 2000000)
        p8_flush_cartdata();
    p8_update_input();
    p8_check_for_pause();
    m_frames++;
}

// The port keeps time: frames are due at fixed points, 1/30 or 1/60 s apart to the microsecond, so
// that a game runs at PICO-8's speed whatever a single frame takes.
static p8_clock_t next_frame;

static unsigned frame_time(void)
{
    return p8_port_frame_time(MAX(m_fps, 1));
}

// How far behind its time the running frame is, in microseconds
static int64_t lateness(void)
{
    return (int64_t)(p8_clock() - next_frame);
}

static void next_frame_time(void)
{
    const int64_t late = lateness();
    // A long calculation or a menu isn't made up for
    if (m_no_frame_delay || late > 4 * (int64_t)frame_time() || late < -4 * (int64_t)frame_time())
        next_frame = p8_clock();
    else if (late < 0)
        p8_port_wait_until(next_frame);

    p8_port_tick();
    const unsigned elapsed = p8_clock_delta(m_start_time, p8_clock());
    m_actual_fps = elapsed ? (1000000 + elapsed / 2) / elapsed : 9999;
    m_start_time = p8_clock();
    next_frame += frame_time();
}

void p8_render(void)
{
    p8_port_render();
}

void p8_flip()
{
    p8_port_render();
    next_frame_time();
    p8_post_flip();
}

void p8_check_for_next_frame()
{
    if (p8_clock_delta(m_start_time, p8_clock()) > frame_time()) {
        if (in_main_loop)
            p8_check_for_pause();
        else
            p8_flip();
    }
}

static int p8_main_loop()
{
    unsigned updates_since_last_flip = 0;

    next_frame = p8_clock() + frame_time();
    in_main_loop = true;
    for (;;)
    {
        int ret = lua_update();
        if (ret != 0) {
            in_main_loop = false;
            return ret;
        }
        updates_since_last_flip++;

        // Behind time: leave out the drawing, but no more than three times in a row
        if (lateness() < 0 || updates_since_last_flip >= 4 || m_no_frame_skip) {
            ret = lua_draw();
            if (ret != 0) {
                in_main_loop = false;
                return ret;
            }
            p8_flip();
            updates_since_last_flip = 0;
        } else {
            next_frame_time();
            p8_post_flip();
        }
    }
}

unsigned p8_elapsed_time(void)
{
    p8_clock_t now = p8_clock();
    unsigned elapsed_time;
    if (m_start_time == 0)
        elapsed_time = 0;
    else
        elapsed_time = p8_clock_ms(p8_clock_delta(m_start_time, now));
    return elapsed_time;
}

void p8_check_for_pause(void)
{
    if (!m_dialog_showing) {
        if (cart_running || lua_running) {
            if ((m_buttonsp[0] & BUTTON_MASK_ESCAPE) != 0)
                p8_abort();
        }
        if (cart_running) {
            if ((m_buttonsp[0] & BUTTON_MASK_PAUSE) != 0)
                p8_show_pause_menu();
        }
    }
}

void p8_seed_rng_state(uint32_t seed)
{
    uint32_t hi, lo;

    if (seed == 0) {
        hi = 0x60009755;
        lo = 0xdeadbeef;
    } else {
        seed &= 0x7fffffff;

        // seed is already a full 32-bit fix32 value; use it directly.
        hi = seed ^ 0xbead29ba;
        lo = seed;
    }

    for (int i = 0; i < 32; i++) {
        hi = (hi << 16) | (hi >> 16);
        hi += lo;
        lo += hi;
    }

    m_memory[MEMORY_RNG_STATE] = hi & 0xFF;
    m_memory[MEMORY_RNG_STATE + 1] = (hi >> 8) & 0xFF;
    m_memory[MEMORY_RNG_STATE + 2] = (hi >> 16) & 0xFF;
    m_memory[MEMORY_RNG_STATE + 3] = (hi >> 24) & 0xFF;
    m_memory[MEMORY_RNG_STATE + 4] = lo & 0xFF;
    m_memory[MEMORY_RNG_STATE + 5] = (lo >> 8) & 0xFF;
    m_memory[MEMORY_RNG_STATE + 6] = (lo >> 16) & 0xFF;
    m_memory[MEMORY_RNG_STATE + 7] = (lo >> 24) & 0xFF;
}

void p8_reset(void)
{
    uint8_t cursor_x = m_memory[MEMORY_CURSOR];
    uint8_t cursor_y = m_memory[MEMORY_CURSOR + 1];
    memset(m_memory + MEMORY_DRAWSTATE, 0, MEMORY_DRAWSTATE_SIZE);
    memset(m_memory + MEMORY_HARDWARESTATE, 0, MEMORY_HARDWARESTATE_SIZE);
    m_memory[MEMORY_SCREEN_PHYS] = 0x60;
    m_memory[MEMORY_MAP_START] = 0x20;
    m_memory[MEMORY_MAP_WIDTH] = 128;
    m_memory[MEMORY_RW_MASK] = 0xff;
    pencolor_set(6);
    reset_color();
    clip_set(0, 0, P8_WIDTH, P8_HEIGHT);
    // time(NULL) is a plain integer; shift left 16 to make it a fix32 integer.
    p8_seed_rng_state((uint32_t)time(NULL) << 16);
    m_memory[MEMORY_CURSOR] = cursor_x;
    m_memory[MEMORY_CURSOR + 1] = cursor_y;
}

static void p8_common_reset_cart()
{
    p8_close_cartdata();
    audio_stop();
    if (!lua_running) {
        lua_shutdown_api();
        lua_load_api();
    }
    p8_reset();
    m_frames = 0;
    p8_reset_input();
    p8_update_input();
}

void p8_new_cart(void)
{
    assert(!cart_running);
    m_current_cart_file_name[0] = '\0';
    m_real_current_cart_file_name[0] = '\0';
    memset(m_cart_memory, 0, CART_MEMORY_SIZE);
    memset(m_cart_label, 0, CART_LABEL_SIZE);
    memset(m_memory, 0, CART_MEMORY_SIZE);
    p8_common_reset_cart();
}

void p8_reset_cart(void)
{
    in_main_loop = false;
    p8_dialog_reset();
    memcpy(m_memory, m_cart_memory, CART_MEMORY_SIZE);
    p8_common_reset_cart();
}

static void p8_reset_cart_and_screen(void)
{
    p8_reset_cart();
    memset(m_memory + MEMORY_SCREEN, 0, MEMORY_SCREEN_SIZE);
    m_memory[MEMORY_CURSOR] = 0;
    m_memory[MEMORY_CURSOR + 1] = 0;
}

void __attribute__ ((noreturn)) p8_abort()
{
    assert(cart_running);
    longjmp(jmpbuf_restart, 1);
}

void __attribute__ ((noreturn)) p8_restart()
{
    assert(cart_running);
    restart = true;
    p8_abort();
}

void p8_quit()
{
    quit_requested = true;
    if (cart_running || lua_running)
        p8_abort();
}

bool p8_is_cart_running(void)
{
    return cart_running;
}

bool p8_is_quit_requested(void)
{
    return quit_requested;
}

int p8_make_full_path(char *ret, int ret_size, const char *dir_path, const char *file_name)
{
    if (!ret || !dir_path || !file_name || ret_size < 3) {
        errno = EINVAL;
        return -1;
    }

    if (strcmp(file_name, "..") == 0) {
        if (strcmp(dir_path, ".") == 0) {
            ret[0] = '.';
            ret[1] = '.';
            ret[2] = '\0';
        } else {
            const char *slash = strrchr(dir_path, '/');
            if (!slash)
                slash = strrchr(dir_path, '\\');
            /* Get the last component (after the last slash, or the whole string if no slash) */
            const char *last_component = slash ? slash + 1 : dir_path;
            if ((slash && strcmp(last_component, "..") == 0) ||
                (!slash && strcmp(dir_path, "..") == 0)) {
                int written = snprintf(ret, ret_size, "%s/%s", dir_path, file_name);
                if (written < 0 || (size_t)written >= (size_t)ret_size)
                    return -1;
            } else if (slash && slash[1] == '\0' && dir_path[1] == ':' && slash==dir_path+2) {
                // If going up a directory from the root of a drive,
                // go up to the list of drives rather than the current
                // directory of the drive.
                // i.e. "C:\" -> "" rather than "C:\" -> "C:"
                ret[0] = '\0';
            } else if (slash && dir_path[1] == ':' && slash==dir_path+2) {
                // If going up to the root of the drive don't erase
                // the trailing slash.
                if (slash - dir_path + 2 > (size_t)ret_size) {
                    errno = ENAMETOOLONG;
                    return -1;
                }
                memcpy(ret, dir_path, slash + 1 - dir_path);
                ret[slash + 1 - dir_path] = '\0';
            } else if (slash && slash==dir_path) {
                ret[0] = '/';
                ret[1] = '\0';
            } else if (slash) {
                // Go up one directory
                if (slash - dir_path + 1 > (size_t)ret_size) {
                    errno = ENAMETOOLONG;
                    return -1;
                }
                memcpy(ret, dir_path, slash - dir_path);
                ret[slash - dir_path] = '\0';
            } else if (dir_path[0] == '\0') {
                ret[0] = '\0';
            } else {
                ret[0] = '.';
                ret[1] = '\0';
            }
        }
    } else if (dir_path[0] == '\0' || strcmp(dir_path, ".") == 0) {
        if (strtcpy(ret, file_name, ret_size) == -1)
            return -1;
    } else {
        // Build full path with dir/file
        int written = snprintf(ret, ret_size, "%s/%s", dir_path, file_name);
        if (written < 0 || (size_t)written >= (size_t)ret_size)
            return -1;
    }
    return 0;
}

int p8_resolve_relative_path(char *dest_filename, const char *src_filename, size_t dest_size, bool for_cstore)
{
    if (src_filename[0] == '/' || src_filename[1] == ':')
        return strtcpy(dest_filename, src_filename, dest_size);

    if (!m_current_cart_dir[0])
        return strtcpy(dest_filename, src_filename, dest_size);

    for (int pass=1;pass<=(for_cstore?1:2);pass++) {
        const char *cart_dir = (pass == 1) ? DEFAULT_CARTS_PATH : m_current_cart_dir;
        int ret = snprintf(dest_filename, dest_size, "%s/%s", cart_dir, src_filename);
        if (pass == (for_cstore ? 1 : 2) || access(dest_filename, F_OK) == 0)
            return (ret > 0 && (size_t)ret < dest_size) ? ret : -1;
    }

    return -1;
}

void p8_set_skip_main_loop_if_no_callbacks(bool skip)
{
    skip_main_loop_if_no_callbacks = skip;
}

bool p8_get_skip_main_loop_if_no_callbacks(void)
{
    return skip_main_loop_if_no_callbacks;
}

// The file is opened for each write and closed again, so that what a game saves is on the card even
// if the kit is switched off a moment later. Games may call dset() in every frame: writes are two
// seconds apart, and only if something changed.
bool p8_open_cartdata(const char *id)
{
    if (cartdata_path[0])
        return false;
    int ret = MKDIR(CARTDATA_PATH);
    if (ret == -1 && errno != EEXIST) {
        return false;
    }
    int length = snprintf(cartdata_path, sizeof(cartdata_path), "%s/%s", CARTDATA_PATH, id);
    if (length < 0 || (size_t)length >= sizeof(cartdata_path)) {
        cartdata_path[0] = '\0';
        return false;
    }
    uint8_t *dst = m_memory + MEMORY_CARTDATA;
    size_t n = 0;
    FILE *file = fopen(cartdata_path, "rb");
    if (file) {
        n = fread(dst, 1, MEMORY_CARTDATA_SIZE, file);
        fclose(file);
    }
    if (n < MEMORY_CARTDATA_SIZE) {
        memset(dst + n, 0, MEMORY_CARTDATA_SIZE - n);
    }
    memcpy(cartdata_saved, dst, MEMORY_CARTDATA_SIZE);
    cartdata_time = p8_clock();
    return true;
}

void p8_flush_cartdata(void)
{
    if (cartdata_path[0] && cartdata_needs_flush) {
        cartdata_needs_flush = false;
        cartdata_time = p8_clock();
        const uint8_t *src = m_memory + MEMORY_CARTDATA;
        if (memcmp(cartdata_saved, src, MEMORY_CARTDATA_SIZE) == 0)
            return;
        FILE *file = fopen(cartdata_path, "wb");
        if (file) {
            if (fwrite(src, MEMORY_CARTDATA_SIZE, 1, file) == 1)
                memcpy(cartdata_saved, src, MEMORY_CARTDATA_SIZE);
            fclose(file);
        }
    }
}

void p8_delayed_flush_cartdata(void)
{
    cartdata_needs_flush = true;
}

void p8_close_cartdata(void)
{
    p8_flush_cartdata();
    cartdata_path[0] = '\0';
}

void p8_show_io_icon(bool show)
{
    if (show) {
        overlay_draw_icon(io_icon, P8_WIDTH - 8, 0);
    } else {
        overlay_draw_rectfill(P8_WIDTH - 8, 0, P8_WIDTH-1, 7, OVERLAY_TRANSPARENT_COLOR);
        p8_dialog_draw_stack();
    }
    p8_flip();
}

/* Wraps text into multiple lines, breaking at spaces when possible.
 * Returns the number of lines (1 to max_lines).
 * Each output line is null-terminated.
 * output_lines is assumed to be: char output_lines[max_lines][max_chars_per_line+1]
 */
int wrap_text(const char *text, int max_lines, int max_chars_per_line, char *output_lines)
{
    int text_len = (int)strlen(text);
    int output_line_count = 0;
    int text_pos = 0;

    /* Handle empty string case */
    if (text_len == 0) {
        output_lines[0] = '\0';
        return 1;
    }

    while (text_pos < text_len && output_line_count < max_lines) {
        char *line = output_lines + (output_line_count * (max_chars_per_line + 1));
        int line_len = 0;
        int space_pos = -1;

        /* Find where to break: look for space within max_chars_per_line */
        while (text_pos + line_len < text_len && line_len < max_chars_per_line) {
            if (text[text_pos + line_len] == ' ') {
                space_pos = line_len;
            }
            line_len++;
        }

        /* If text needs more lines than max_lines, truncate */
        if (output_line_count >= max_lines - 1 && text_pos + line_len < text_len) {
            /* Copy remaining text truncated to max_chars_per_line */
            int copy_len = max_chars_per_line;
            if (copy_len > text_len - text_pos)
                copy_len = text_len - text_pos;
            memcpy(line, text + text_pos, copy_len);
            line[copy_len] = '\0';
            output_line_count++;
            break;
        }

        /* If we reached end of text */
        if (text_pos + line_len >= text_len) {
            int copy_len = text_len - text_pos;
            memcpy(line, text + text_pos, copy_len);
            line[copy_len] = '\0';
            output_line_count++;
            break;
        }

        /* We hit max_chars_per_line boundary */
        if (space_pos >= 0) {
            /* Break at last space */
            memcpy(line, text + text_pos, space_pos);
            line[space_pos] = '\0';
            /* Skip the space */
            text_pos += space_pos + 1;
        } else {
            /* Force break after max_chars_per_line */
            memcpy(line, text + text_pos, max_chars_per_line);
            line[max_chars_per_line] = '\0';
            text_pos += max_chars_per_line;
        }

        output_line_count++;
    }

    return output_line_count;
}

void p8_show_error_dialog(const char **lines, int line_count, p8_error_severity_t severity)
{
    assert(line_count <= 4);

    char wrapped_lines[16][29];
    p8_dialog_control_t controls[18];
    int control_count = 0;

    /* Add label controls for each line, wrapping if necessary */
    for (int i = 0; i < line_count; i++) {
        if (!lines[i][0])
            continue;
        fprintf(stderr, "%s\n", lines[i]);

        int num_wrapped = wrap_text(lines[i], 16 - control_count, 28, &wrapped_lines[control_count][0]);
        for (int j = 0; j < num_wrapped; j++) {
            controls[control_count] = (p8_dialog_control_t)DIALOG_LABEL(wrapped_lines[control_count]);
            control_count++;
        }
    }

    /* Add spacing and button bar */
    controls[control_count++] = (p8_dialog_control_t)DIALOG_SPACING();
    controls[control_count++] = (p8_dialog_control_t)DIALOG_BUTTONBAR_OK_ONLY();

    p8_dialog_t error_dialog;
    const char *title = (severity == P8_ERROR_WARNING) ? "warning" : "error";
    p8_dialog_init(&error_dialog, title, controls, control_count, 120);
    p8_dialog_run(&error_dialog);
    p8_dialog_cleanup(&error_dialog);
}

void p8_show_lua_error_dialog(void)
{
    const char *err_type;
    char err_msg[256];
    char position[33];
    int lineno = 0;
    err_msg[0] = '\0';
    lua_get_error(&err_type, err_msg, sizeof(err_msg), NULL, &lineno);
    snprintf(position, sizeof(position), "at line %d", lineno);

    const char *lines[] = {
        err_type ? err_type : "",
        err_msg,
        position
    };
    p8_show_error_dialog(lines, 3, P8_ERROR_ERROR);
}


/* Clipboard functions */
void p8_clipboard_set(const char *text)
{
    strtcpy(m_clipboard, text, sizeof(m_clipboard));
}

char *p8_clipboard_get(void)
{
    char *text;
    text = strdup(m_clipboard);
    return text;
}
