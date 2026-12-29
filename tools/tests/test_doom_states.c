// Host test of Doom's P_SetMobjState (prboom-go/components/prboom/p_mobj.c): the version with one bit per
// state against PrBoom 2.5.0's version with a full table, on random state tables full of cycles, with
// actions that set the state of other things (as A_Look, A_Chase and A_Explode do).
// sed -n '/^boolean P_SetMobjState/,/^  }/p' prboom-go/components/prboom/p_mobj.c > /tmp/set_state.inc
// cc -I /tmp tools/tests/test_doom_states.c -o /tmp/t && /tmp/t
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NUMSTATES 1076
#define S_NULL 0
typedef unsigned char byte;
typedef int boolean;
enum { false, true };
typedef unsigned short statenum_t;
typedef struct mobj_s mobj_t;
typedef struct { int sprite, frame, tics; void (*action)(mobj_t *); statenum_t nextstate; } state_t;
struct mobj_s { state_t *state; int tics, sprite, frame, id; };

static state_t states[NUMSTATES];
static mobj_t things[4];
static unsigned trace;
static int budget, warnings, depth, deepest, removed;

static void note(unsigned v) { trace = (trace ^ v) * 16777619u; }
static void P_RemoveMobj(mobj_t *m) { note(9000 + m->id); removed++; }
static void doom_printf(const char *text) { note(9999); warnings++; (void)text; }

#define P_SetMobjState new_version
#include "set_state.inc"
#undef P_SetMobjState

static boolean old_version(mobj_t *mobj, statenum_t state)
{
    state_t *st;
    static statenum_t seenstate_tab[NUMSTATES];
    statenum_t *seenstate = seenstate_tab;
    static int recursion;
    statenum_t i = state;
    boolean ret = true;
    statenum_t tempstate[NUMSTATES];

    if (recursion++)
        memset(seenstate = tempstate, 0, sizeof tempstate);
    do
    {
        if (state == S_NULL)
        {
            mobj->state = (state_t *)S_NULL;
            P_RemoveMobj(mobj);
            ret = false;
            break;
        }
        st = &states[state];
        mobj->state = st;
        mobj->tics = st->tics;
        mobj->sprite = st->sprite;
        mobj->frame = st->frame;
        if (st->action)
            st->action(mobj);
        seenstate[state] = 1 + st->nextstate;
        state = st->nextstate;
    } while (!mobj->tics && !seenstate[state]);
    if (ret && !mobj->tics)
        doom_printf("Warning: State Cycle Detected");
    if (!--recursion)
        for (; (state = seenstate[i]); i = state - 1)
            seenstate[i] = 0;
    return ret;
}

static boolean (*set_state)(mobj_t *, statenum_t);

static void action(mobj_t *m)
{
    int from = m->state - states;
    note(from * 4 + m->id);
    if (budget <= 0 || depth >= 5 || from % 3)
        return;
    budget--;
    if (++depth > deepest)
        deepest = depth;
    // another thing, or this one, as when a monster wakes
    note(set_state(&things[(from / 3) % 4], (from * 31 + 7) % NUMSTATES));
    depth--;
}

static unsigned run(boolean (*version)(mobj_t *, statenum_t), unsigned seed)
{
    set_state = version;
    trace = 2166136261u;
    srand(seed);
    int span = 2 + rand() % 40; // short jumps make cycles
    for (int i = 0; i < NUMSTATES; i++)
        states[i] = (state_t){i, i * 2, rand() % 4 ? 0 : 1 + rand() % 9, rand() % 2 ? action : NULL,
                              rand() % 50 ? (i / span * span + rand() % span) % NUMSTATES : 0};
    for (int i = 0; i < 4; i++)
        things[i] = (mobj_t){&states[1], 1, 0, 0, i};
    for (int i = 0; i < 200; i++)
    {
        budget = 50;
        note(version(&things[i % 4], rand() % NUMSTATES));
        for (int t = 0; t < 4; t++)
            note(things[t].tics), note(things[t].sprite), note(things[t].frame);
    }
    return trace;
}

int main(void)
{
    int failed = 0, old_warnings = 0, new_warnings = 0;
    for (unsigned seed = 1; seed <= 2000; seed++)
    {
        warnings = 0;
        unsigned a = run(old_version, seed);
        old_warnings += warnings;
        warnings = 0;
        unsigned b = run(new_version, seed);
        new_warnings += warnings;
        failed += a != b;
    }
    printf("%d of 2000 tables differ; cycles found: %d before, %d now; %d deep; %d removals\n",
           failed, old_warnings, new_warnings, deepest, removed);
    return failed || old_warnings != new_warnings || !old_warnings || deepest < 3;
}
