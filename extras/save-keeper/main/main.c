// Save keeper: backups of what games have saved, and the way back. MIT licence, see extras/LICENCE.txt.
#include "saves.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ui.h>

#define BACKUPS_MAX 200

static void size_text(char *out, size_t size, uint32_t bytes)
{
    if (bytes < 1024 * 1024)
        snprintf(out, size, "%u KB", (unsigned)((bytes + 1023) / 1024));
    else
        snprintf(out, size, "%u.%u MB", (unsigned)(bytes >> 20), (unsigned)((bytes & 0xFFFFF) * 10 >> 20));
}

static char busy[80];
static void show_progress(int percent)
{
    ui_busy(busy, percent);
}

static void say_busy(const char *what, const char *title)
{
    snprintf(busy, sizeof(busy), "%s%.40s", what, title);
    ui_busy(busy, 0);
}

// ---- One game ----

typedef struct {backup_t list[BACKUPS_MAX]; int count; bool save;} page_t; // save: there is one, so "Back up now" is the first row

static void backup_row(int row, int x, int y, int width, bool marked, void *arg)
{
    const page_t *page = arg;
    const uint16_t color = marked ? ui_color.mark_text : ui_color.text, weak = marked ? ui_color.mark_text : ui_color.dim;
    char text[64], size[16];
    if (page->save && row == 0)
    {
        ui_text(ui_font, x, y, marked ? color : ui_color.accent, "Back up now");
        return;
    }
    const backup_t *backup = &page->list[row - page->save];
    size_text(size, sizeof(size), backup->size);
    ui_text(ui_font, x + width - ui_width(ui_font, size), y, weak, size);
    snprintf(text, sizeof(text), "No. %d", backup->number);
    ui_text(ui_font, x, y, color, text);
    struct tm t;
    localtime_r(&backup->time, &t);
    if (!backup->time || !strftime(text, sizeof(text), "%d %b %Y  %H:%M", &t))
        strcpy(text, "no date");
    ui_text(ui_font, x + 64, y, color, text);
}

static bool make_backup(game_t *game, const char *title, bool quiet) // quiet: only failures get a message
{
    const char *error;
    say_busy("Backing up ", title);
    switch (backup_make(game, show_progress, &error))
    {
    case BACKUP_DONE:
        if (!quiet)
            ui_tell("Backed up", "Every file was read back and compared.");
        return true;
    case BACKUP_SAME:
        if (!quiet)
            ui_tell("Nothing new", "The newest backup is the same as the save.");
        return true;
    default:
        ui_tell("Not backed up", error);
        return false;
    }
}

static void game_page(game_t *game)
{
    static page_t *page;
    char title[96], system[96], right[64], size[16], text[256];
    int row = 0;
    if (!page)
        page = plat_alloc(sizeof(page_t));
    if (!page)
        return;
    game_title(game, title, system, sizeof(title));
    while (true)
    {
        page->count = backups_list(game, page->list, BACKUPS_MAX);
        page->save = game->files > 0;
        size_text(size, sizeof(size), game->size);
        if (page->save)
            snprintf(right, sizeof(right), "%d file%s, %s", game->files, game->files == 1 ? "" : "s", size);
        else
            strcpy(right, "save is gone");
        if (!page->count && !page->save)
            return; // the last backup of a game without a save was deleted
        const uint32_t keys = ui_list(title, right, "A choose   B back", page->count + page->save, &row, backup_row, page);
        if (keys & (KIT_B | KIT_MENU))
            return;
        if (!(keys & KIT_A))
            continue;
        if (page->save && row == 0)
        {
            make_backup(game, title, false);
            continue;
        }

        const int number = page->list[row - page->save].number;
        const char *const items[] = {"Put this one back", "Delete this backup"};
        snprintf(text, sizeof(text), "Backup no. %d", number);
        const int choice = ui_menu(text, items, 2, 0);
        if (choice == 0)
        {
            snprintf(text, sizeof(text), "The save of this game goes back to backup no. %d.%s", number,
                     page->save ? " What you have now is kept as a backup first." : "");
            if (!ui_ask("Put it back?", text, "Put it back"))
                continue;
            if (page->save && !make_backup(game, title, true))
                continue;
            say_busy("Putting back ", title);
            const char *error = backup_restore(game, number, show_progress);
            // What is on the card has changed, so look again; the game moves in the list
            char *key = strdup(game->key);
            saves_scan();
            game = NULL;
            for (int i = 0; i < game_count && key; i++)
                if (strcmp(games[i].key, key) == 0)
                    game = &games[i];
            free(key);
            ui_tell(error ? "Not put back" : "Done", error ? error : "The save is back. Start the game and load it.");
            if (!game)
                return;
            row = 0;
        }
        else if (choice == 1)
        {
            snprintf(text, sizeof(text), "Backup no. %d of this game will be gone for good.%s", number,
                     !page->save && page->count == 1 ? " It is the last copy: the game's own save is gone too." : "");
            if (!ui_ask("Delete it?", text, "Delete it"))
                continue;
            const char *error = backup_delete(game, number);
            if (error)
                ui_tell("Not deleted", error);
            else
            {
                game->backups--; // the number stays taken until the next start, which does no harm
            }
        }
    }
}

// ---- All games ----

static void game_row(int row, int x, int y, int width, bool marked, void *arg)
{
    const uint16_t color = marked ? ui_color.mark_text : ui_color.text, weak = marked ? ui_color.mark_text : ui_color.dim;
    char title[96], system[96], text[32];
    if (row == 0)
    {
        ui_text(ui_font, x, y, marked ? color : ui_color.accent, "Back up everything");
        return;
    }
    const game_t *game = &games[row - 1];
    game_title(game, title, system, sizeof(title));
    if (game->backups)
        snprintf(text, sizeof(text), "%d backup%s", game->backups, game->backups == 1 ? "" : "s");
    else
        strcpy(text, "no backup");
    const int end = x + width - ui_width(ui_font, "00 backups");
    ui_text(ui_font, x + width - ui_width(ui_font, text), y, game->backups || marked ? weak : ui_color.accent, text);
    ui_text_fit(ui_font, end - 56, y, 50, weak, system);
    ui_text_fit(ui_font, x, y, end - 64 - x, color, title);
}

static void everything(void)
{
    int made = 0, same = 0, failed = 0, left = 0;
    char title[96], text[200];
    const char *error = "";
    for (int i = 0; i < game_count; i++)
    {
        const char *problem;
        if (!games[i].files)
            continue;
        if (left || (plat_buttons() & KIT_B)) // B held: stop between two games
        {
            left++;
            continue;
        }
        game_title(&games[i], title, NULL, sizeof(title));
        snprintf(busy, sizeof(busy), "%d of %d: %.40s", i + 1, game_count, title);
        ui_busy(busy, 0);
        switch (backup_make(&games[i], show_progress, &problem))
        {
        case BACKUP_DONE: made++; break;
        case BACKUP_SAME: same++; break;
        default: failed++; error = problem; break;
        }
    }
    int used = snprintf(text, sizeof(text), "%d backed up, %d had nothing new.", made, same);
    if (failed)
        used += snprintf(text + used, sizeof(text) - used, " %d failed: %s", failed, error);
    if (left)
        snprintf(text + used, sizeof(text) - used, " %d left out, because you held B.", left);
    ui_tell(failed ? "Not everything is backed up" : left ? "Stopped" : "Done", text);
}

void kit_main(void)
{
    if (!ui_init())
        return;
    ui_page("Save keeper", NULL, "");
    if (!kit_card_ready())
    {
        ui_tell("No card", "The card can't be read. Put it in and start the app again.");
        ui_exit();
        return;
    }
    ui_busy("Looking for saves ...", -1);
    if (!saves_scan())
    {
        ui_tell("Not enough memory", "Press RESET and start the app again.");
        ui_exit();
        return;
    }

    int row = 0;
    while (true)
    {
        char right[32];
        uint32_t keys;
        if (game_count)
        {
            snprintf(right, sizeof(right), games_cut ? "first %d games" : "%d game%s", game_count, game_count == 1 ? "" : "s");
            keys = ui_list("Save keeper", right, "A choose   MENU leave", game_count + 1, &row, game_row, NULL);
        }
        else
        {
            ui_page("Save keeper", NULL, "MENU leave");
            ui_text_wrap(ui_font, 16, 60, 288, ui_color.text, "No saves here yet.\n\nPlay a game and save in it, or in the game's menu. Then come back to keep a copy.");
            ui_present();
            keys = ui_keys(-1);
        }
        if (keys & KIT_MENU)
        {
            const char *const items[] = {"Back to the launcher"};
            if (ui_menu("Save keeper", items, 1, 0) == 0)
                break;
        }
        else if ((keys & KIT_A) && game_count)
        {
            if (row == 0)
                everything();
            else
                game_page(&games[row - 1]);
        }
    }
    ui_exit();
}
