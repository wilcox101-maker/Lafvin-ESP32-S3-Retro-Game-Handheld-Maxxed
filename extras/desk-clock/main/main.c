// Desk clock: a large clock with alarm, timer and stopwatch. MIT licence, see extras/LICENCE.txt.
// The kit has no clock chip: the time is the launcher's (Wi-Fi or set by hand) and is lost without power.
#include <ui.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

UI_FONT(digits);
UI_FONT(numbers);

#define SETTINGS APP_DATA "/desk-clock.txt"
#define RATE 32000
#define SNOOZE_MS (5 * 60 * 1000)
#define RING_MS (10 * 60 * 1000) // then it gives up
#define LAPS 99

enum {PAGE_CLOCK, PAGE_ALARM, PAGE_TIMER, PAGE_WATCH, PAGES};
static const char *const page_names[] = {"Clock", "Alarm", "Timer", "Stopwatch"};
enum {ONCE, EVERY_DAY, WEEKDAYS, WEEKENDS, REPEATS};
static const char *const repeat_names[] = {"Once", "Every day", "Monday to Friday", "Saturday and Sunday"};
enum {TUNE_BEEPS, TUNE_CHIMES, TUNE_ARCADE, TUNES};
static const char *const tune_names[] = {"Beeps", "Chimes", "Arcade"};
static const char *const days[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
static const char *const months[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September",
                                     "October", "November", "December"};

static struct
{
    int alarm_on, alarm_hour, alarm_minute, alarm_repeat, tune, loudness;
    int timer_seconds;
    int twelve, dim;
} set;

static int64_t alarm_rung;          // the minute the alarm last rang in, or was set in
static int64_t snooze_until;        // 0: no
static int64_t timer_end, timer_left; // end while it runs, left while it waits
static bool timer_running;
static int64_t watch_start, watch_kept;
static bool watch_running;
static int64_t laps[LAPS];
static int lap_count;
static enum {QUIET, RING_ALARM, RING_TIMER} ringing;

static void load_settings(void)
{
    char *cfg = card_load(SETTINGS, NULL, 4096);
#define LIMIT(name, missing, least, most) set.name = cfg_int(cfg, #name, missing); if (set.name < least || set.name > most) set.name = missing
    LIMIT(alarm_on, 0, 0, 1);
    LIMIT(alarm_hour, 7, 0, 23);
    LIMIT(alarm_minute, 0, 0, 59);
    LIMIT(alarm_repeat, EVERY_DAY, 0, REPEATS - 1);
    LIMIT(tune, 0, 0, TUNES - 1);
    LIMIT(loudness, 70, 10, 100);
    LIMIT(timer_seconds, 300, 1, 99 * 3600 + 59 * 60 + 59);
    LIMIT(twelve, 0, 0, 1);
    LIMIT(dim, 1, 0, 1);
    free(cfg);
}

static void save_settings(void)
{
    char cfg[256];
    const int size = snprintf(cfg, sizeof(cfg), "alarm_on=%d\nalarm_hour=%d\nalarm_minute=%d\nalarm_repeat=%d\ntune=%d\nloudness=%d\ntimer_seconds=%d\ntwelve=%d\ndim=%d\n",
        set.alarm_on, set.alarm_hour, set.alarm_minute, set.alarm_repeat, set.tune, set.loudness, set.timer_seconds, set.twelve, set.dim);
    if (!kit_card_ready() || !card_folders(APP_DATA) || !card_save(SETTINGS, cfg, size))
        ui_tell("Not saved", "The settings could not be written to the card. They stay until you leave the app.");
}

static struct tm local(time_t when)
{
    struct tm t;
    localtime_r(&when, &t);
    return t;
}

static bool alarm_day(int weekday)
{
    const bool weekend = weekday == 0 || weekday == 6;
    return set.alarm_repeat == WEEKDAYS ? !weekend : set.alarm_repeat == WEEKENDS ? weekend : true;
}

// Runs 50 times a second, in every menu too. True: something rings, leave what you are doing.
static bool watch_time(void)
{
    if (ringing)
        return true;
    const time_t now = plat_time();
    const struct tm t = local(now);
    if (set.alarm_on && t.tm_hour == set.alarm_hour && t.tm_min == set.alarm_minute && now / 60 != alarm_rung && alarm_day(t.tm_wday))
    {
        alarm_rung = now / 60;
        snooze_until = 0;
        ringing = RING_ALARM;
    }
    else if (snooze_until && plat_ms() >= snooze_until)
    {
        snooze_until = 0;
        ringing = RING_ALARM;
    }
    else if (timer_running && plat_ms() >= timer_end)
    {
        timer_running = false;
        timer_left = set.timer_seconds * 1000LL;
        ringing = RING_TIMER;
    }
    return ringing != QUIET;
}

static void clock_text(char *out, size_t size, int hour, int minute)
{
    if (set.twelve)
        snprintf(out, size, "%d:%02d", (hour + 11) % 12 + 1, minute);
    else
        snprintf(out, size, "%02d:%02d", hour, minute);
}

static void centred(const ui_font_t *font, int y, uint16_t color, const char *text)
{
    ui_text(font, (KIT_WIDTH - ui_width(font, text)) / 2, y, color, text);
}

// "Clock  Alarm  Timer  Stopwatch" with the open one marked
static void tabs(int page)
{
    ui_page("", "", NULL);
    int x = 6;
    for (int i = 0; i < PAGES; i++)
    {
        const int width = ui_width(ui_font, page_names[i]) + 14;
        if (i == page)
            ui_box(x, 3, width, 20, ui_color.mark);
        ui_text(ui_font, x + 7, 13 - ui_font_height(ui_font) / 2, i == page ? ui_color.mark_text : ui_color.dim, page_names[i]);
        x += width + 4;
    }
}

static void footer(const char *text)
{
    ui_box(0, UI_BOTTOM, KIT_WIDTH, KIT_HEIGHT - UI_BOTTOM, ui_color.panel);
    ui_text_fit(ui_font, 8, UI_BOTTOM + (KIT_HEIGHT - UI_BOTTOM - ui_font_height(ui_font)) / 2, KIT_WIDTH - 16, ui_color.dim, text);
}

// ---- Ringing ----

// One 50th of a second of sound, `at` in 50ths since the start
static void tune(int at, int16_t *out)
{
    static float phase;
    static const short chimes[] = {659, 523, 587, 392, 392, 587, 659, 523}; // the hour bell's four notes, both ways
    static const short arcade[] = {523, 659, 784, 1047, 784, 1047, 1319, 1568};
    float hertz = 0, fade = 1;
    switch (set.tune)
    {
    case TUNE_BEEPS:
        hertz = at % 50 < 24 && at % 6 < 4 ? 1760 : 0;
        break;
    case TUNE_CHIMES:
        hertz = at % 250 < 200 ? chimes[at % 250 / 25] : 0;
        fade = 1 - (at % 25) / 26.0f;
        break;
    case TUNE_ARCADE:
        hertz = at % 60 < 32 ? arcade[at % 60 / 4] : 0;
        break;
    }
    const float grow = at < 500 ? 0.25f + 0.75f * at / 500 : 1; // quiet at first, full after ten seconds
    for (int i = 0; i < RATE / 50; i++)
    {
        phase += hertz / RATE;
        phase -= (int)phase;
        float value = phase < 0.5f ? phase * 4 - 1 : 3 - phase * 4; // a triangle: softer than a square, louder than a sine
        out[i * 2] = out[i * 2 + 1] = hertz ? (int16_t)(value * fade * grow * 20000) : 0;
    }
}

static void ring(void)
{
    const bool alarm = ringing == RING_ALARM;
    const int64_t start = plat_ms();
    int16_t *samples = malloc(RATE / 50 * 4);
    char text[16];
    ui_idle = NULL; // the keys are ours now
    ui_release();
    plat_light(100);
    for (int at = 0; plat_ms() - start < RING_MS; at++)
    {
        if (at % 25 == 0)
        {
            const struct tm t = local(plat_time());
            const bool bright = at / 25 % 2 == 0;
            ui_box(0, 0, KIT_WIDTH, KIT_HEIGHT, bright ? ui_color.mark : ui_color.back);
            clock_text(text, sizeof(text), t.tm_hour, t.tm_min);
            centred(ui_font_title, 24, bright ? ui_color.mark_text : ui_color.title, alarm ? "ALARM" : "TIME IS UP");
            centred(&font_digits, 70, bright ? ui_color.mark_text : ui_color.text, text);
            centred(ui_font, 200, bright ? ui_color.mark_text : ui_color.text, alarm ? "A  five more minutes      B  stop" : "A or B  stop");
            ui_present();
        }
        const uint32_t keys = ui_keys(0);
        if (alarm && (keys & KIT_A))
        {
            snooze_until = plat_ms() + SNOOZE_MS;
            break;
        }
        if (keys & (KIT_A | KIT_B | KIT_START | KIT_MENU))
            break;
        if (samples)
        {
            tune(at, samples);
            plat_sound(samples, RATE / 50, set.loudness); // paces the loop
        }
        else
            plat_delay(20);
    }
    if (samples)
    {
        memset(samples, 0, RATE / 50 * 4);
        plat_sound(samples, RATE / 50, 0);
        free(samples);
    }
    ringing = QUIET;
    ui_idle = watch_time;
    if (alarm && set.alarm_repeat == ONCE && !snooze_until)
    {
        set.alarm_on = 0;
        save_settings();
    }
}

// ---- Settings ----

static int month_days(int year, int month) // month 0 to 11
{
    static const char length[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return month == 1 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 29 : length[month];
}

static void set_clock(void)
{
    struct tm t = local(plat_time());
    int values[] = {t.tm_hour, t.tm_min, t.tm_mday, t.tm_mon, t.tm_year + 1900}, field = 0;
    const int x[] = {52, 172, 24, 82, 236};
    if (values[4] < 2026 || values[4] > 2099)
        values[4] = 2026;
    while (true)
    {
        char text[24];
        ui_page("Set the time", NULL, "Arrows change   A done   B cancel");
        for (int i = 0; i < 5; i++)
        {
            const ui_font_t *font = i < 2 ? &font_numbers : ui_font_title;
            const int y = i < 2 ? 70 : 150;
            snprintf(text, sizeof(text), i < 2 ? "%02d" : "%d", values[i]);
            const char *shown = i == 3 ? months[values[3]] : text;
            const int width = ui_width(font, shown);
            if (i == field)
                ui_box(x[i] - 6, y - 6, width + 12, ui_font_height(font) + 12, ui_color.mark);
            ui_text(font, x[i], y, i == field ? ui_color.mark_text : ui_color.text, shown);
        }
        ui_text(&font_numbers, 140, 70, ui_color.dim, ":");
        ui_present();
        const uint32_t keys = ui_keys(-1);
        const int step = keys & KIT_UP ? 1 : keys & KIT_DOWN ? -1 : 0;
        if (keys & (KIT_LEFT | KIT_RIGHT))
            field = (field + (keys & KIT_LEFT ? 4 : 1)) % 5;
        else if (keys & KIT_A)
            break;
        else if (keys & (KIT_B | KIT_MENU | UI_BREAK))
            return;
        const int least[] = {0, 0, 1, 0, 2026}, count[] = {24, 60, month_days(values[4], values[3]), 12, 74};
        values[field] = least[field] + (values[field] - least[field] + step + count[field]) % count[field];
        if (values[2] > month_days(values[4], values[3]))
            values[2] = month_days(values[4], values[3]);
    }
    t = (struct tm){.tm_hour = values[0], .tm_min = values[1], .tm_mday = values[2], .tm_mon = values[3], .tm_year = values[4] - 1900, .tm_isdst = -1};
    plat_set_time(mktime(&t));
    alarm_rung = plat_time() / 60; // no alarm for the minute it was just set to
}

static bool menu(void) // true: leave the app
{
    const char *const items[] = {"Set the time", set.twelve ? "Show 24 hours" : "Show 12 hours",
                                 set.dim ? "Don't dim at night" : "Dim at night (22:00 to 7:00)", "Back to the launcher"};
    switch (ui_menu("Desk clock", items, 4, 0))
    {
    case 0:
        set_clock();
        break;
    case 1:
        set.twelve = !set.twelve;
        save_settings();
        break;
    case 2:
        set.dim = !set.dim;
        save_settings();
        break;
    case 3:
        if ((set.alarm_on || snooze_until || timer_running) && !ui_ask("Leave the clock?", "Alarm and timer only ring while this app is open.", "Leave"))
            break;
        return true;
    }
    return false;
}

// ---- Pages ----

static void draw_clock(bool alone, const struct tm *t)
{
    char text[64];
    if (alone)
        ui_box(0, 0, KIT_WIDTH, KIT_HEIGHT, ui_color.back);
    else
    {
        tabs(PAGE_CLOCK);
        footer("LEFT/RIGHT light   START page   MENU");
    }
    clock_text(text, sizeof(text), t->tm_hour, t->tm_min);
    centred(&font_digits, 62, ui_color.text, text);
    // A minute hand in a line: it moves twice a second and nothing else has to be drawn
    ui_box(30, 146, 260, 2, ui_color.panel);
    ui_box(30, 146, 260 * t->tm_sec / 59, 2, ui_color.accent);
    snprintf(text, sizeof(text), "%s, %d %s%s", days[t->tm_wday], t->tm_mday, months[t->tm_mon], !set.twelve ? "" : t->tm_hour < 12 ? "   am" : "   pm");
    centred(ui_font_title, 156, ui_color.title, text);
    if (snooze_until || set.alarm_on)
    {
        char at[16];
        const struct tm again = local(plat_time() + (snooze_until - plat_ms()) / 1000);
        clock_text(at, sizeof(at), snooze_until ? again.tm_hour : set.alarm_hour, snooze_until ? again.tm_min : set.alarm_minute);
        const int hour = snooze_until ? again.tm_hour : set.alarm_hour;
        snprintf(text, sizeof(text), snooze_until ? "Rings again at %s%s" : "Alarm %s%s", at, !set.twelve ? "" : hour < 12 ? " am" : " pm");
        centred(ui_font, 184, ui_color.dim, text);
    }
}

static void draw_alarm(int row)
{
    char text[32];
    tabs(PAGE_ALARM);
    footer("LEFT/RIGHT change   START next page");
    const char *const names[] = {"Alarm", "Hour", "Minute", "Rings", "Sound", "Loudness"};
    for (int i = 0; i < 6; i++)
    {
        const int y = 34 + i * 25;
        const uint16_t color = i == row ? ui_color.mark_text : ui_color.text;
        if (i == row)
            ui_box(8, y - 2, 304, 24, ui_color.mark);
        switch (i)
        {
        case 0: strcpy(text, set.alarm_on ? "On" : "Off"); break;
        case 1: snprintf(text, sizeof(text), "%02d", set.alarm_hour); break;
        case 2: snprintf(text, sizeof(text), "%02d", set.alarm_minute); break;
        case 3: strcpy(text, repeat_names[set.alarm_repeat]); break;
        case 4: strcpy(text, tune_names[set.tune]); break;
        case 5: snprintf(text, sizeof(text), "%d %%", set.loudness); break;
        }
        ui_text(ui_font, 18, y, color, names[i]);
        ui_text(ui_font, 130, y, color, text);
    }
    ui_text(ui_font, 18, 190, ui_color.dim, "Rings only while this app is open.");
}

static void draw_timer(int field)
{
    char text[24];
    const int64_t left = timer_running ? timer_end - plat_ms() : timer_left;
    const int seconds = (left + 999) / 1000, parts[] = {seconds / 3600, seconds / 60 % 60, seconds % 60};
    const int x[] = {36, 126, 216};
    const bool editing = !timer_running && timer_left == set.timer_seconds * 1000LL;
    tabs(PAGE_TIMER);
    footer(timer_running ? "A pause   B back to the start" : editing ? "Arrows set   A start   START next page" : "A go on   B back to the start");
    for (int i = 0; i < 3; i++)
    {
        snprintf(text, sizeof(text), "%02d", parts[i]);
        if (editing && i == field)
            ui_box(x[i] - 6, 74, ui_width(&font_numbers, text) + 12, ui_font_height(&font_numbers) + 14, ui_color.mark);
        ui_text(&font_numbers, x[i], 82, editing && i == field ? ui_color.mark_text : ui_color.text, text);
        if (i < 2)
            ui_text(&font_numbers, x[i] + 68, 80, ui_color.dim, ":");
        ui_text(ui_font, x[i] + 6, 134, ui_color.dim, i == 0 ? "hours" : i == 1 ? "minutes" : "seconds");
    }
    ui_box(30, 170, 260, 8, ui_color.panel);
    ui_box(30, 170, 260 * left / (set.timer_seconds * 1000LL), 8, ui_color.accent);
}

static void duration(char *out, size_t size, int64_t ms)
{
    if (ms >= 3600000)
        snprintf(out, size, "%d:%02d:%02d.%d", (int)(ms / 3600000), (int)(ms / 60000 % 60), (int)(ms / 1000 % 60), (int)(ms / 100 % 10));
    else
        snprintf(out, size, "%02d:%02d.%d", (int)(ms / 60000), (int)(ms / 1000 % 60), (int)(ms / 100 % 10));
}

static void draw_watch(void)
{
    char text[32], time[24];
    tabs(PAGE_WATCH);
    footer(watch_running ? "A stop   B lap" : "A start   B clear");
    duration(text, sizeof(text), watch_kept + (watch_running ? plat_ms() - watch_start : 0));
    // Digits are equally wide, so it doesn't tremble
    centred(&font_numbers, 50, ui_color.text, text);
    for (int i = 0; i < 5 && i < lap_count; i++)
    {
        const int lap = lap_count - 1 - i;
        snprintf(text, sizeof(text), "Lap %d", lap + 1);
        ui_text(ui_font, 40, 108 + i * 21, ui_color.dim, text);
        duration(time, sizeof(time), laps[lap] - (lap ? laps[lap - 1] : 0));
        ui_text(ui_font, 120, 108 + i * 21, ui_color.text, time);
        duration(time, sizeof(time), laps[lap]);
        ui_text(ui_font, 220, 108 + i * 21, ui_color.dim, time);
    }
}

void kit_main(void)
{
    int page = PAGE_CLOCK, alarm_row = 0, field = 1, light = -1;
    bool alone = false, unsaved = false;
    if (!ui_init())
        return;
    load_settings();
    timer_left = set.timer_seconds * 1000LL;
    alarm_rung = plat_time() / 60;
    ui_idle = watch_time;
    int64_t touched = plat_ms();

    while (true)
    {
        if (ringing)
        {
            ring();
            light = -1;
            alone = false;
            touched = plat_ms();
        }
        const struct tm t = local(plat_time());
        const bool night = set.dim && (t.tm_hour >= 22 || t.tm_hour < 7);
        if (plat_ms() - touched > 20000 && page == PAGE_CLOCK)
            alone = true;
        const int wanted = alone && night && ui_light > 4 ? 4 : ui_light;
        if (wanted != light)
            plat_light(light = wanted);

        int wait = 100;
        if (page == PAGE_CLOCK)
        {
            draw_clock(alone, &t);
            wait = 500;
        }
        else if (page == PAGE_ALARM)
        {
            draw_alarm(alarm_row);
            wait = 1000;
        }
        else if (page == PAGE_TIMER)
            draw_timer(field);
        else
            draw_watch();
        ui_present();

        const uint32_t keys = ui_keys(wait);
        if (keys && keys != UI_BREAK)
            touched = plat_ms();
        else if (unsaved && plat_ms() - touched > 1500) // not at every step while a button is held
        {
            unsaved = false;
            save_settings();
        }
        if (!keys || keys == UI_BREAK)
            continue;
        if (alone) // the first press only brings the page back
        {
            alone = false;
            continue;
        }
        if (keys & (KIT_START | KIT_SELECT))
        {
            page = (page + (keys & KIT_START ? 1 : PAGES - 1)) % PAGES;
            continue;
        }
        if (keys & KIT_MENU)
        {
            if (menu())
                break;
            touched = plat_ms();
            continue;
        }
        const int step = keys & (KIT_RIGHT | KIT_A) ? 1 : keys & KIT_LEFT ? -1 : 0;
        if (page == PAGE_CLOCK)
        {
            if (keys & (KIT_LEFT | KIT_RIGHT))
                ui_light = keys & KIT_RIGHT ? (ui_light < 10 ? 10 : ui_light > 90 ? 100 : ui_light + 10) : (ui_light > 10 ? ui_light - 10 : 4);
        }
        else if (page == PAGE_ALARM)
        {
            if (keys & (KIT_UP | KIT_DOWN))
                alarm_row = (alarm_row + (keys & KIT_UP ? 5 : 1)) % 6;
            else if (step)
            {
                switch (alarm_row)
                {
                case 0: set.alarm_on = !set.alarm_on; break;
                case 1: set.alarm_hour = (set.alarm_hour + 24 + step) % 24; break;
                case 2: set.alarm_minute = (set.alarm_minute + 60 + step) % 60; break;
                case 3: set.alarm_repeat = (set.alarm_repeat + REPEATS + step) % REPEATS; break;
                case 4: set.tune = (set.tune + TUNES + step) % TUNES; break;
                case 5: set.loudness = set.loudness + step * 10 > 100 ? 100 : set.loudness + step * 10 < 10 ? 10 : set.loudness + step * 10; break;
                }
                alarm_rung = plat_time() / 60; // passing over the present minute must not ring
                snooze_until = 0;
                unsaved = true;
            }
        }
        else if (page == PAGE_TIMER)
        {
            const int64_t whole = set.timer_seconds * 1000LL;
            if (keys & KIT_A)
            {
                if (timer_running)
                    timer_left = timer_end - plat_ms();
                else
                    timer_end = plat_ms() + timer_left;
                timer_running = !timer_running;
            }
            else if (keys & KIT_B)
            {
                timer_running = false;
                timer_left = whole;
            }
            else if (!timer_running && timer_left == whole)
            {
                if (keys & (KIT_LEFT | KIT_RIGHT))
                    field = (field + (keys & KIT_LEFT ? 2 : 1)) % 3;
                else
                {
                    int parts[] = {set.timer_seconds / 3600, set.timer_seconds / 60 % 60, set.timer_seconds % 60};
                    const int count = field == 0 ? 100 : 60;
                    parts[field] = (parts[field] + count + (keys & KIT_UP ? 1 : -1)) % count;
                    set.timer_seconds = parts[0] * 3600 + parts[1] * 60 + parts[2];
                    if (set.timer_seconds == 0)
                        set.timer_seconds = 1;
                    timer_left = set.timer_seconds * 1000LL;
                    unsaved = true;
                }
            }
        }
        else if (keys & KIT_A)
        {
            if (watch_running)
                watch_kept += plat_ms() - watch_start;
            watch_start = plat_ms();
            watch_running = !watch_running;
        }
        else if (keys & KIT_B)
        {
            if (!watch_running)
                watch_kept = lap_count = 0;
            else if (lap_count < LAPS)
                laps[lap_count++] = watch_kept + plat_ms() - watch_start;
        }
    }
    if (unsaved)
        save_settings();
    ui_exit();
}
