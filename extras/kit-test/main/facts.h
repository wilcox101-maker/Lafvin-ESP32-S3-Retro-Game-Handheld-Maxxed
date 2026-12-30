// What the pages of Kit test show. facts.c asks the chip, tools/tests/apps/kit-test/host.c makes it up for the PC.
// MIT licence, see extras/LICENCE.txt.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define LINES 16
typedef char lines_t[LINES][53]; // 52 letters fit across the screen

// Each fills in lines and returns how many. Nothing here writes to the flash or the card.
int facts_card(lines_t out);
int facts_card_speed(lines_t out);   // takes a few seconds
int facts_memory(lines_t out);
int facts_memory_speed(lines_t out);
int facts_chip(lines_t out);
int facts_flash(lines_t out);
int facts_wifi(lines_t out);         // takes a few seconds

void led_set(int red, int green, int blue);
void wait_frame(void);

// Times of the ten buttons, looked at once a millisecond (buttons.c)
typedef struct
{
    uint32_t presses, bounces; // bounces: changes of the contact within 10 ms of a press or release
    uint32_t held_ms;          // the last press
} button_time_t;
extern button_time_t button_times[10];
void buttons_step(uint32_t held, uint32_t now_ms); // held as kit_buttons() gives it
void buttons_watch(bool on);
