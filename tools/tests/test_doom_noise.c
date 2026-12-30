// Host test of Doom's P_NoiseAlert (prboom-go/components/prboom/p_enemy.c): the version that keeps the sectors
// in a list against PrBoom 2.5.0's version that calls itself, on random levels with closed doors, lines that
// block sound, one-sided lines and lines with the same sector on both sides.
// sed -n '/^static void P_FloodSound/,/^\/\/ P_CheckMeleeRange/p' prboom-go/components/prboom/p_enemy.c > /tmp/noise.inc
// cc -I /tmp tools/tests/test_doom_noise.c -o /tmp/t && /tmp/t
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ML_TWOSIDED 4
#define ML_SOUNDBLOCK 64
#define MAXSECTORS 400
#define MAXLINES 1600

typedef struct line_s { int flags, sidenum[2], open; } line_t;
typedef struct sector_s {
    int soundtraversed, validcount, linecount;
    struct mobj_s *soundtarget;
    struct sector_s *soundnext;
    line_t **lines;
} sector_t;
typedef struct { sector_t *sector; } side_t;
typedef struct { sector_t *sector; } subsector_t;
typedef struct mobj_s { subsector_t *subsector; } mobj_t;

static sector_t sectors[MAXSECTORS];
static side_t sides[MAXLINES * 2];
static line_t lines[MAXLINES], *lists[MAXSECTORS][MAXLINES];
static int validcount, openrange, depth, deepest, opened;

static void P_SetTarget(mobj_t **where, mobj_t *what) { *where = what; }
static void P_LineOpening(line_t *line) { openrange = line->open; opened++; }

#include "noise.inc"

static void P_RecursiveSound(sector_t *sec, int soundblocks, mobj_t *soundtarget)
{
    if (sec->validcount == validcount && sec->soundtraversed <= soundblocks + 1)
        return;
    if (++depth > deepest)
        deepest = depth;
    sec->validcount = validcount;
    sec->soundtraversed = soundblocks + 1;
    P_SetTarget(&sec->soundtarget, soundtarget);
    for (int i = 0; i < sec->linecount; i++)
    {
        line_t *check = sec->lines[i];
        if (!(check->flags & ML_TWOSIDED))
            continue;
        P_LineOpening(check);
        if (openrange <= 0)
            continue;
        sector_t *other = sides[check->sidenum[sides[check->sidenum[0]].sector == sec]].sector;
        if (!(check->flags & ML_SOUNDBLOCK))
            P_RecursiveSound(other, soundblocks, soundtarget);
        else if (!soundblocks)
            P_RecursiveSound(other, 1, soundtarget);
    }
    depth--;
}

int main(void)
{
    static struct { int valid, traversed; mobj_t *target; } want[MAXSECTORS];
    int differ = 0, noises = 0, once = 0, twice = 0, quiet = 0, old_lines = 0, new_lines = 0;
    subsector_t where;
    mobj_t emitter = {&where}, targets[2];

    for (int level = 1; level <= 3000; level++)
    {
        srand(level);
        int count = 1 + rand() % MAXSECTORS, total = rand() % (count * 3 + 1) + 1, reach = 1 + rand() % 12;
        if (total > MAXLINES)
            total = MAXLINES;
        memset(sectors, 0, sizeof sectors);
        for (int i = 0; i < count; i++)
            sectors[i].lines = lists[i];
        for (int i = 0; i < total; i++)
        {
            int a = rand() % count, b = rand() % 20 ? (a + 1 + rand() % reach) % count : a; // mostly near ones
            lines[i] = (line_t){(rand() % 10 ? ML_TWOSIDED : 0) | (rand() % 8 ? 0 : ML_SOUNDBLOCK),
                                {i * 2, i * 2 + 1}, rand() % 8 ? 64 : 0};
            sides[i * 2].sector = &sectors[a];
            sides[i * 2 + 1].sector = &sectors[b];
            sectors[a].lines[sectors[a].linecount++] = &lines[i];
            if (a != b)
                sectors[b].lines[sectors[b].linecount++] = &lines[i];
        }
        for (int noise = 0; noise < 5; noise++, noises++) // the marks of earlier noises stay, as in the game
        {
            static sector_t before[MAXSECTORS];
            mobj_t *target = &targets[rand() % 2];
            where.sector = &sectors[rand() % count];
            memcpy(before, sectors, sizeof before);
            validcount++;
            opened = 0;
            P_RecursiveSound(where.sector, 0, target);
            old_lines += opened;
            for (int i = 0; i < count; i++)
            {
                want[i].valid = sectors[i].validcount;
                want[i].traversed = sectors[i].soundtraversed;
                want[i].target = sectors[i].soundtarget;
            }
            memcpy(sectors, before, sizeof before);
            validcount--;
            opened = 0;
            P_NoiseAlert(target, &emitter);
            new_lines += opened;
            for (int i = 0; i < count; i++)
            {
                differ += want[i].valid != sectors[i].validcount || want[i].traversed != sectors[i].soundtraversed ||
                          want[i].target != sectors[i].soundtarget;
                if (sectors[i].validcount != validcount)
                    quiet++;
                else
                    sectors[i].soundtraversed == 1 ? once++ : twice++;
            }
        }
    }
    printf("%d noises: %d sectors differ; %d reached freely, %d past a blocking line, %d not; "
           "the old version went %d deep; lines looked at: %d before, %d now\n",
           noises, differ, once, twice, quiet, deepest, old_lines, new_lines);
    return differ || !once || !twice || !quiet || deepest < 100;
}
