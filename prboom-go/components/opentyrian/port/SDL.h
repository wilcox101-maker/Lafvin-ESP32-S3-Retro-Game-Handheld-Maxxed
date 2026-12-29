// The small part of SDL2's interface that OpenTyrian uses, written for Retro-Go (tyr_port.c).
// Not SDL: names and key numbers match so that the engine's files need few changes.
// Copyright (C) 2026 wilcox101-maker. Licence: GPL-2.0-or-later.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t Uint8;
typedef int8_t Sint8;
typedef uint16_t Uint16;
typedef int16_t Sint16;
typedef uint32_t Uint32;
typedef int32_t Sint32;
typedef uint64_t Uint64;
typedef int64_t Sint64;

#define SDL_VERSION_ATLEAST(a, b, c) 0
#define SDL_PRINTF_FORMAT_STRING
#define SDL_PRINTF_VARARG_FUNC(n) __attribute__((format(printf, n, n + 1)))

// Both the kit and the PCs this is tested on are little endian
#define SDL_LIL_ENDIAN 1234
#define SDL_BIG_ENDIAN 4321
#define SDL_BYTEORDER SDL_LIL_ENDIAN
#define SDL_SwapLE16(x) ((Uint16)(x))
#define SDL_SwapLE32(x) ((Uint32)(x))
#define SDL_SwapBE16(x) __builtin_bswap16(x)

// ---- Start and stop
#define SDL_Init(flags) 0
#define SDL_InitSubSystem(flags) 0
#define SDL_QuitSubSystem(flags) ((void)0)
#define SDL_GetError() ""
#define SDL_GetBasePath() ((char *)NULL)
#define SDL_free free
Uint32 tyr_ticks(void);
void tyr_delay(Uint32 ms);
#define SDL_GetTicks tyr_ticks
#define SDL_Delay tyr_delay

// ---- Messages
enum { SDL_LOG_CATEGORY_APPLICATION };
void tyr_log(int level, const char *format, ...) __attribute__((format(printf, 2, 3)));
void tyr_fatal(const char *message);
void tyr_kit_words(char *text, size_t size);
#define SDL_LogDebug(category, ...) tyr_log(4, __VA_ARGS__)
#define SDL_Log(...) tyr_log(3, __VA_ARGS__)
#define SDL_LogWarn(category, ...) tyr_log(2, __VA_ARGS__)
#define SDL_LogError(category, ...) tyr_log(1, __VA_ARGS__)

// ---- Pictures
typedef struct { int x, y, w, h; } SDL_Rect;
typedef struct { Uint8 r, g, b, a; } SDL_Color;
typedef struct { Uint8 BitsPerPixel, BytesPerPixel; } SDL_PixelFormat;
typedef struct
{
    SDL_PixelFormat *format;
    int w, h, pitch;
    void *pixels;
} SDL_Surface;
typedef struct SDL_Window SDL_Window;
typedef struct SDL_Texture SDL_Texture;

void tyr_fill_rect(SDL_Surface *surface, const SDL_Rect *rect, Uint8 color);
#define SDL_FillRect tyr_fill_rect
// The only use copies one full screen onto another
#define SDL_BlitSurface(src, src_rect, dst, dst_rect) memcpy((dst)->pixels, (src)->pixels, (size_t)(src)->pitch * (src)->h)
// The kit's colour format: RGB565, high byte first
#define SDL_MapRGB(format, r, g, b) \
    ((Uint32)__builtin_bswap16((Uint16)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))))
#define SDL_GetNumVideoDisplays() 1

// ---- Sound
typedef Uint32 SDL_AudioDeviceID;
enum { AUDIO_S8 = 0x8008, AUDIO_S16SYS = 0x8010, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE = 1, SDL_INIT_AUDIO = 0x10, SDL_INIT_VIDEO = 0x20, SDL_INIT_JOYSTICK = 0x200 };
typedef struct
{
    int freq;
    Uint16 format;
    Uint8 channels;
    Uint16 samples;
    void (*callback)(void *userdata, Uint8 *stream, int len);
    void *userdata;
} SDL_AudioSpec;
// Converts the game's 8 bit 11025 Hz sounds to 16 bit at a whole multiple of that rate
typedef struct { Uint8 *buf; int len, len_cvt, len_mult, times; } SDL_AudioCVT;
int tyr_audio_cvt_init(SDL_AudioCVT *cvt, int src_rate, int dst_rate);
int tyr_audio_cvt_run(SDL_AudioCVT *cvt);
SDL_AudioDeviceID tyr_audio_open(const SDL_AudioSpec *want, SDL_AudioSpec *got);
void tyr_audio_pause(bool pause);
void tyr_audio_lock(void);
void tyr_audio_unlock(void);
#define SDL_BuildAudioCVT(cvt, sf, sc, sr, df, dc, dr) tyr_audio_cvt_init(cvt, sr, dr)
#define SDL_ConvertAudio tyr_audio_cvt_run
#define SDL_OpenAudioDevice(name, capture, want, got, changes) tyr_audio_open(want, got)
#define SDL_PauseAudioDevice(device, pause) tyr_audio_pause(pause)
#define SDL_CloseAudioDevice(device) tyr_audio_pause(true)
#define SDL_LockAudioDevice(device) tyr_audio_lock()
#define SDL_UnlockAudioDevice(device) tyr_audio_unlock()

// ---- Keys. The numbers are the USB keyboard ones, as in SDL2.
typedef enum
{
    SDL_SCANCODE_UNKNOWN = 0,
    SDL_SCANCODE_A = 4, SDL_SCANCODE_B, SDL_SCANCODE_C, SDL_SCANCODE_D, SDL_SCANCODE_E, SDL_SCANCODE_F, SDL_SCANCODE_G,
    SDL_SCANCODE_H, SDL_SCANCODE_I, SDL_SCANCODE_J, SDL_SCANCODE_K, SDL_SCANCODE_L, SDL_SCANCODE_M, SDL_SCANCODE_N,
    SDL_SCANCODE_O, SDL_SCANCODE_P, SDL_SCANCODE_Q, SDL_SCANCODE_R, SDL_SCANCODE_S, SDL_SCANCODE_T, SDL_SCANCODE_U,
    SDL_SCANCODE_V, SDL_SCANCODE_W, SDL_SCANCODE_X, SDL_SCANCODE_Y, SDL_SCANCODE_Z,
    SDL_SCANCODE_1 = 30, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_5, SDL_SCANCODE_6,
    SDL_SCANCODE_7, SDL_SCANCODE_8, SDL_SCANCODE_9, SDL_SCANCODE_0,
    SDL_SCANCODE_RETURN = 40, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_TAB, SDL_SCANCODE_SPACE,
    SDL_SCANCODE_MINUS, SDL_SCANCODE_EQUALS, SDL_SCANCODE_LEFTBRACKET, SDL_SCANCODE_RIGHTBRACKET, SDL_SCANCODE_BACKSLASH,
    SDL_SCANCODE_SEMICOLON = 51, SDL_SCANCODE_APOSTROPHE, SDL_SCANCODE_GRAVE, SDL_SCANCODE_COMMA, SDL_SCANCODE_PERIOD,
    SDL_SCANCODE_SLASH, SDL_SCANCODE_CAPSLOCK,
    SDL_SCANCODE_F1 = 58, SDL_SCANCODE_F2, SDL_SCANCODE_F3, SDL_SCANCODE_F4, SDL_SCANCODE_F5, SDL_SCANCODE_F6,
    SDL_SCANCODE_F7, SDL_SCANCODE_F8, SDL_SCANCODE_F9, SDL_SCANCODE_F10, SDL_SCANCODE_F11, SDL_SCANCODE_F12,
    SDL_SCANCODE_SCROLLLOCK = 71,
    SDL_SCANCODE_INSERT = 73, SDL_SCANCODE_HOME, SDL_SCANCODE_PAGEUP, SDL_SCANCODE_DELETE, SDL_SCANCODE_END,
    SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_RIGHT, SDL_SCANCODE_LEFT, SDL_SCANCODE_DOWN, SDL_SCANCODE_UP,
    SDL_SCANCODE_NUMLOCKCLEAR = 83,
    SDL_SCANCODE_KP_ENTER = 88, SDL_SCANCODE_KP_1, SDL_SCANCODE_KP_2, SDL_SCANCODE_KP_3, SDL_SCANCODE_KP_4,
    SDL_SCANCODE_KP_5, SDL_SCANCODE_KP_6, SDL_SCANCODE_KP_7, SDL_SCANCODE_KP_8, SDL_SCANCODE_KP_9, SDL_SCANCODE_KP_0,
    SDL_SCANCODE_LCTRL = 224, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_LALT, SDL_SCANCODE_LGUI, SDL_SCANCODE_RCTRL,
    SDL_SCANCODE_RSHIFT, SDL_SCANCODE_RALT,
    SDL_NUM_SCANCODES = 256
} SDL_Scancode;
typedef Sint32 SDL_Keycode;
typedef enum { KMOD_NONE = 0, KMOD_SHIFT = 0x3, KMOD_CTRL = 0xC0, KMOD_ALT = 0x300, KMOD_GUI = 0xC00 } SDL_Keymod;
enum { SDLK_LEFTBRACKET = '[', SDLK_RIGHTBRACKET = ']', SDLK_a = 'a', SDLK_b = 'b', SDLK_c = 'c', SDLK_d = 'd', SDLK_e = 'e', SDLK_f = 'f', SDLK_g = 'g', SDLK_h = 'h', SDLK_i = 'i', SDLK_j = 'j', SDLK_k = 'k', SDLK_l = 'l', SDLK_m = 'm', SDLK_n = 'n', SDLK_o = 'o', SDLK_p = 'p', SDLK_q = 'q', SDLK_r = 'r', SDLK_s = 's', SDLK_t = 't', SDLK_u = 'u', SDLK_v = 'v', SDLK_w = 'w', SDLK_x = 'x', SDLK_y = 'y', SDLK_z = 'z' };

// The kit's buttons. In play each has its own key; in menus A confirms and B goes back,
// so the queue the menus read gets tyr_menu_scancode() of it.
#define TYR_KEY_A      SDL_SCANCODE_SPACE
#define TYR_KEY_B      SDL_SCANCODE_KP_ENTER
#define TYR_KEY_SELECT SDL_SCANCODE_LCTRL
#define TYR_KEY_START  SDL_SCANCODE_LALT
#define tyr_menu_scancode(key) ((key) == TYR_KEY_B ? SDL_SCANCODE_ESCAPE : (key))

const char *tyr_key_name(SDL_Scancode key);
SDL_Scancode tyr_key_from_name(const char *name);
#define SDL_GetScancodeName tyr_key_name
#define SDL_GetScancodeFromName tyr_key_from_name

void tyr_text_input(bool start);
#define SDL_StartTextInput() tyr_text_input(true)
#define SDL_StopTextInput() tyr_text_input(false)

// ---- Events
enum { SDL_QUIT = 0x100, SDL_WINDOWEVENT = 0x200, SDL_KEYDOWN = 0x300, SDL_KEYUP, SDL_TEXTINPUT = 0x303, SDL_MOUSEMOTION = 0x400, SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP };
enum { SDL_WINDOWEVENT_RESIZED = 5, SDL_WINDOWEVENT_FOCUS_GAINED = 12, SDL_WINDOWEVENT_FOCUS_LOST };
enum { SDL_RELEASED, SDL_PRESSED };
typedef union
{
    Uint32 type;
    struct { Uint32 type; Uint8 event; } window;
    struct { Uint32 type; Uint8 state, repeat; struct { SDL_Scancode scancode; SDL_Keycode sym; Uint16 mod; } keysym; } key;
    struct { Uint32 type; char text[8]; } text;
    struct { Uint32 type; Sint32 x, y, xrel, yrel; } motion;
    struct { Uint32 type; Uint8 button; Sint32 x, y; } button;
} SDL_Event;
bool tyr_poll_event(SDL_Event *event);
#define SDL_PollEvent tyr_poll_event
#define SDL_PushEvent(event) ((void)(event))

// ---- Mouse and joystick: the kit has neither
enum { SDL_BUTTON_LEFT = 1, SDL_BUTTON_MIDDLE, SDL_BUTTON_RIGHT, SDL_DISABLE = 0, SDL_ENABLE = 1, SDL_IGNORE = 0 };
#define SDL_BUTTON(n) (1 << ((n) - 1))
#define SDL_BUTTON_LMASK SDL_BUTTON(SDL_BUTTON_LEFT)
#define SDL_BUTTON_MMASK SDL_BUTTON(SDL_BUTTON_MIDDLE)
#define SDL_BUTTON_RMASK SDL_BUTTON(SDL_BUTTON_RIGHT)
#define SDL_ShowCursor(on) ((void)0)
#define SDL_SetRelativeMouseMode(on) ((void)0)
typedef struct SDL_Joystick SDL_Joystick;

size_t tyr_strlcpy(char *dst, const char *src, size_t size);
#define SDL_strlcpy tyr_strlcpy
