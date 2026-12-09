// moody, a pack for open-field on the OP-1 Field (OS 1.7.3): a small looper that always listens, living where the
// unit's sequencers live, through levels 5 and 6 of the base's interface. It changes no place of the firmware and
// names no address of it. Its parts follow what the manual of Chase Bliss's MOOD MKII says that pedal's small looper
// does in its tape mode; it is not that pedal, and nothing of Chase Bliss's is in it.
//
// This version is the looper in four ways of playing: as a tape, stretched (grains), in bursts (the sounds
// found in the loop, up to eight, as the steps of a pattern; that way is after what the manual of Chase Bliss's Bad
// Mood says of its burst mode, and how it is made is this pack's own), and masked (the tape, broken by what is
// played over it: this pack's own, after what its owner wants of the Bad Mood's mask mode and the MOOD's envelope
// mode together). And two things for every way: dirt and a smear. moody_core.h says how each is made.
// The MOOD's own third mode, its second side and its "slip" are not in it. The page is the pack's own drawing
// (moody_page.h says what it shows): two discs of lines, what is played and the loop, and the four knobs in the
// corners.
//
// What the owner meets:
//   `moody` in the list of sequencers, for the synth and for the drum. Chosen and switched on (the sequencer's key),
//   it hears the instrument the unit is on, the synth or the drum, as it stands behind its own effect, and plays its
//   loop into that instrument's sound: so the loop goes wherever the instrument goes, into the tape too when the
//   tape records. From then on and in every mode; in the tape's and the mixer's it stays with the instrument the
//   unit was on last. It hears neither the other instrument nor the tape. It plays no notes and takes no key of
//   the keyboard.
//   On the sequencer's screen:
//     the red knob pressed     while it listens: what it heard last plays as a loop
//                              while the loop plays, let go at once: it listens again
//                              while the loop plays, held down: what is played is added to the loop for as long
//     the third knob clicked   the next way of playing: TAPE, STRETCH, BURST, MASK (pressed and let go without
//                              turning)
//     the second knob clicked  in time with the unit's tempo, or free again. In time, the tape's length is a part
//                              of a bar or a number of bars (a 32nd to 8 bars, thirds and their halves between;
//                              of those that fit into what was heard, lying at its end), and its corner, headed
//                              SYNC, says how long a time through lasts as heard: that length over the tape's
//                              speed (a bar at half the speed: 2/1). A burst's step is a note
//                              (a half of a bar to a 32nd), and stretched a grain begins every such note; a step
//                              of the third knob is the next of them
//     shift and the blue knob  dirt, 0 to 100: all of the loop bent roughly, the harder the further
//     shift and the second     smear, 0 to 100: the loop smeared out into one wide sound behind itself; at 100
//                              the loop itself is not heard
//     the blue knob            mix, as a pedal's: 0 the sound as it came, 100 the loop alone, 50 a half of each: a
//                              loop made at 50 is as loud as its sound was heard. The sound's share holds for as
//                              long as moody is switched on, loop or none (at 100 nothing is heard until a loop
//                              plays)
//     the second knob          clock: 2000 to 64000 Hz in eleven steps; the loop is 32 seconds to 1 second long,
//                              and lower, longer and duller the lower the clock. 32000 Hz at the start: 2 seconds
//   As a tape:
//     the third knob           length: the part of the loop that plays, 100 (all of it) to 0 (a thousandth)
//     the red knob             speed: back at 4, 2, 1 and a half times, on at a half, 1, 2 and 4 times
//     shift and the third knob the part that plays is moved through the whole loop, from its start (0) to its end
//                              (100): while shift is held, the third corner says where it lies
//   Stretched, the same two knobs mean something else, as the pedal's do (what the tape's were stays set):
//     the third knob           the grains' size: 0 many short ones (46 ms), 100 a quarter of the loop each
//     the red knob             how fast the loop is gone through, without its pitch changing: 50 at its own
//                              speed, 0 it stands on one grain, less than 0 the grains come in backward order
//                              (each still forward), down to -50 at its own speed. The number is the knob's
//                              step, 50 to -50 (the speed is not even along it: a half is at 30)
//   In bursts the two knobs mean:
//     the third knob           speed: how fast the pattern goes, without the pitch changing: a quarter of its own
//                              speed to four times it, by even steps. At 1 (the start) a step is an eighth of
//                              the loop's time. One sound in the loop is one step, again and again
//     the red knob             the sense, 0 to 100: how little of what is played over the pattern stirs it. At 0
//                              (the start) never: the pattern stays as it is. Further up, steps that begin while
//                              what is played is loud enough play any of the loop's sounds, an octave down, a
//                              fifth up, an octave up or as it is
//   Masked, the loop plays as the tape does (at the tape's length and speed), and the two knobs mean:
//     the third knob           the variance, shown as a gauge: in the middle nothing is broken; to the right
//                              the loop is bent (each wave of it driven flat, ducked), to the left crushed
//                              (frames held, on a coarse grid, ducked). The further from the middle, the more
//                              of the loop it takes: next to it only the loop's loudest moments, at the end all
//     the red knob             the sense, 0 to 100, as in bursts: at 0 never. Further up, what is played over the
//                              loop breaks it once loud enough, for as long and a moment after. Not while the
//                              red knob is held to add
//   The loop plays on in every mode of the unit until the sequencer is switched off. Nothing is kept over a restart.
//
// The sound itself is in moody_core.h, which says how it is made; the same file runs on a computer
// (tests/moody_host.cpp), so it can be heard before it goes onto a unit.
//
// What it asks of the base (recipe.json): working memory of half a megabyte for the ring and 32 KiB for the smear's delays behind it (ask 0); a sound stage at the
// unit's sum before the master's effect, which waits for that memory (ask 1); a sequencer (ask 2), which is only the
// switch and the page: its `tick` counts, its `run` counts, nothing more; and a second sound stage at the
// instrument (ask 3).
// The two stages share the work, because the base counts a stage at the instrument twice (it is called for the
// synth and for the drum) and so leaves it half the cycles. The one at the instrument is small: for the instrument
// the unit is on, it keeps the block as it came, and puts in the loop's share that the other stage made of the
// block before (the sound taken down by the mix's share, the loop added); the other instrument's sound it leaves
// alone. The one at the sum does all the looper's work on the block kept, and changes nothing of the sum itself.
// So the loop is heard one block (a 690th of a second) after the sound it belongs to, and goes with the
// instrument wherever that goes.
// The first stage's 70,000 cycles a block and the second's 5,000 are 80,000 in all as the base counts them (the
// second twice), which is what ran on the unit this was written for; the second is a loop of 64 short frames.
// The first is declared so that twice it, where the base switches a stage off, is over what bursts with dirt and
// smear took on that unit (114,000 at 60,000 and 10,000 declared). The stages count the processor's cycles of each
// of their calls, and the page says them at the bottom while shift is held (the first's on average and at the most of the last second
// and the most since the start, then the second's most), so that the numbers can be made true. Where calls take
// so long that the base would switch the first stage off, it first plays the plain loop again, without dirt and
// smear, and the page goes back to the tape and says so.
//
// Whether it is on. The base says when the sequencer is switched on (`run`), and says "stop sounding" when it is
// switched off, when another sequencer is chosen, and when the unit goes to the other instrument. The loop is to play
// on in the last case and not in the first two, so a stop alone settles nothing. What settles it:
//   its page on the screen says so itself (the ask's `shown`: OP1F_SHOWN_OFF or not);
//   a tick: the base ticks a sequencer only while it is on;
//   no tick for some time while the unit is on that instrument: it is off, or another was chosen.
// Until one of the three is seen after a stop, it stays as it was. The log says each step (the first lines of it).
//
// The threads: the two stages run on the audio thread, one after the other, and read single words; the input function (the key thread) only
// adds a turn to a count, notes the red knob going down and up and counts the clicks; `tick` and `run` only count;
// everything else is the frame function's, on the display thread.

#include "build_r6e_card.h"
#include "moody_core.h"
#include "moody_page.h"

enum { ASK_MEMORY = 0, ASK_STAGE = 1, ASK_SEQUENCER = 2, ASK_FEED = 3, FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, BLOCK_LEVEL_6 = 36, FRAMES = 64 };
enum { KNOBS = 4, WAY_TAPE = MOODY_TAPE, WAY_STRETCH = MOODY_STRETCH, WAY_BURST = MOODY_BURST, KNOB_BLUE = 0, KNOB_SECOND = 1, KNOB_THIRD = 2, KNOB_RED = 3, PRESS0 = 61, CLICK0 = 54,
       PRESS_RED = PRESS0 + KNOB_RED, CLICK_THIRD = CLICK0 + KNOB_THIRD, CLICK_SECOND = CLICK0 + KNOB_SECOND, DECLARED = 70000, WAY_MASK = MOODY_MASKED };
// What else there is of the loop's colour in one word (`set_colour`): the dirt and the smear (seven bits each) and
// the mask's variance (seven).
enum { COLOUR_SMEAR = 7, COLOUR_DEPTH = 16 };
enum { HOSTS = 2, MODE_SEQUENCER = 7, STEP = 2, SAID_MOST = 40 };
// A stop is not looked at for STOP_QUIET_MS (a tick still on its way is not taken as "still on"); with the unit on
// the instrument and no tick for STOP_WAIT_MS it is off. A tick comes 64 times a second at the slowest tempo.
enum { STOP_QUIET_MS = 150, STOP_WAIT_MS = 600 };
// How long the stage may take to come up before the page says that it did not: the base clears the memory first,
// and the first frame of a start can last seconds.
enum { READY_MS = 4000, READY_FRAMES = 200 };
enum { STARTING = 0, RUNNING = 1, NO_MEMORY = 2, SWITCHED_OFF = 3, NO_FEED = 4 };
enum { COST_FRAMES = 60 };
// The base switches a stage off until the unit starts again when eight calls within a second take more than twice
// the cycles the stage declared (DECLARED: 140,000). Before that the stage lets go of what costs most: at the
// third call within a second's blocks that took more than COST_REST, first of the dirt and the smear (the way of
// playing stays), and where those were not on, of the grains (the plain loop again; they go within four blocks).
enum { COST_REST = 126000, COST_SPAN = 689, COST_CALLS = 3, REST_COLOURS = MOODY_WAYS };
static_assert(MOODY_BYTES == 557056, "the recipe's memory is the ring's size and the smear's");

static const char LOG_FILE[] = "op1f/moody.cpp";            // the log shows "moody"

// The pack's own card, written by tools/pack_build.py from its recipe.
extern "C" const Op1fCard op1f_card_moody OP1F_NAMED("op1f_card_moody");

// Written by the frame function, read by the stage once a block: single words. `set_moves` is all that says how
// the loop goes in one word, so that the stage never sees a new one beside an old one: the clock and the tape's
// speed (four bits each), the way (two), the amount and 50 (seven), the grain (seven) and the burst's pace (seven).
enum { MOVES_SPEED = 4, MOVES_WAY = 8, MOVES_AMOUNT = 10, MOVES_GRAIN = 17, MOVES_PACE = 24 };
static volatile u32 set_host;                              // the instrument the stage at the instrument works on: 0 the synth, 1 the drum
static volatile u32 set_place;                             // where the part that plays lies in the loop, 0 to 100
static volatile u32 set_colour = MOODY_DEPTH_FIRST << COLOUR_DEPTH;
static volatile u32 set_on, set_length = MOODY_LENGTH_FIRST, set_mix = MOODY_MIX_FIRST, set_sense = MOODY_SENSE_FIRST;
static volatile u32 set_moves = MOODY_CLOCK_FIRST | (MOODY_SPEED_FIRST << MOVES_SPEED) | ((MOODY_AMOUNT_FIRST + MOODY_AMOUNT_MOST) << MOVES_AMOUNT)
                              | (MOODY_GRAIN_FIRST << MOVES_GRAIN) | (MOODY_PACE_FIRST << MOVES_PACE);
// Written by the input function: single words. The stage reads the red knob's two; the frame function the rest.
static volatile u32 red_presses, red_down, way_clicks, sync_clicks;
// In time with the unit's tempo, in one word (`set_sync`): that it is (the lowest bit), the loop's length (four
// bits: a place in MOODY_DIVISION), a burst's step and the grains' note (three bits each).
enum { SYNC_DIVISION = 1, SYNC_STEP = 5, SYNC_GRAIN = 8 };
static volatile u32 set_sync = (MOODY_DIVISION_FIRST << SYNC_DIVISION) | (MOODY_STEP_NOTE_FIRST << SYNC_STEP) | (MOODY_GRAIN_NOTE_FIRST << SYNC_GRAIN);
static volatile u32 turned[KNOBS];                         // each knob's turns since the start
static volatile u32 turned_shift[KNOBS];                   // and with shift held
// Written by `tick`, `run` and `shown`, read by the frame function: single words.
static volatile u32 ticks[HOSTS], runs[HOSTS], stops[HOSTS];
static volatile u32 shown_where, shown_how;
// The stage's own; the frame function reads single words of it for the page.
static Moody moody;
static int* volatile ring;
static volatile u32 blocks, unready;
// What the stage's calls take, in the processor's cycles: the sum and the count since the frame function last
// took them, the most since then, and the most since the start.
static volatile u32 cost_sum, cost_calls, cost_most, cost_ever;
// The tempo as the base says it with every block (Op1fBlock.period), the least and the most since the frame
// function last took them: shown with shift held, while it is being found out what the unit says there.
static volatile u32 period_least = 0xffffffffu, period_most;
static volatile u32 rests, rest_cost, rest_way;          // how often the stage let go of something; at how many cycles; the way it left, or REST_COLOURS for the dirt and the smear
static u32 over_blocks, over_calls, resting;             // the audio thread's own; resting: 1 without dirt and smear, 2 the plain loop
// Between the two stages, the audio thread's own. The block the stage at the instrument kept, which the stage at the
// sum makes into the loop's share of it; how often each did so (a share is fresh when it was made of the block
// kept last, since the call before); how much the sound is to be taken down beside that share, and was at the end
// of the block before; and that the looper is off with nothing left to be heard.
static int feed_left[FRAMES], feed_right[FRAMES];
static u32 feed_count, fed_seen, made_count, made_beats, beats_seen, made_cut, heard_cut, made_quiet;
static volatile u32 feed_most, feed_ever;                // the most cycles a call of the stage at the instrument took

// ---------------------------------------------------------------- the stage, on the audio thread

static inline u32 cycles_now() {
    u32 c;
    asm volatile("%0 = CYCLES;" : "=d"(c));
    return c;
}

// The stage at the instrument, for the instrument the unit is on.
extern "C" void moody_feed(const Op1fBlock* now) OP1F_NAMED("moody_feed");
extern "C" void moody_feed(const Op1fBlock* now) {
    if (now->bytes < (u32)BLOCK_LEVEL_6 || now->host != set_host || now->frames != (u32)FRAMES) return;
    u32 began = cycles_now();
    u32 beats = made_beats;
    u32 fresh = beats != beats_seen && made_count == feed_count ? 1u : 0u;
    beats_seen = beats;
    u32 cut = heard_cut, goal = fresh ? made_cut : 0u;
    // Nothing to put in and nothing to take down (the looper is off, or its stage does not run): not touched.
    if (cut == 0 && goal == 0 && (!fresh || made_quiet)) return;
    if (!fresh) for (u32 i = 0; i < (u32)FRAMES; ++i) feed_left[i] = feed_right[i] = 0;
    int from = (int)cut, way = (int)goal - (int)cut;      // the sound's share moves over the block, there at its end
    int* left = now->left;
    int* right = now->right;
    for (u32 i = 0; i < (u32)FRAMES; ++i) {
        int xl = left[i], xr = right[i];
        u32 dry = (u32)MOODY_ONE - (u32)(from + ((way * (int)(i + 1u)) >> 6));
        left[i] = moody_add(moody_times(xl, dry), feed_left[i]);
        right[i] = moody_add(moody_times(xr, dry), feed_right[i]);
        feed_left[i] = xl;
        feed_right[i] = xr;
    }
    heard_cut = goal;
    feed_count = feed_count + 1u;
    u32 took = cycles_now() - began;
    if (took > feed_most) feed_most = took;
    if (took > feed_ever) feed_ever = took;
}

// The stage at the sum: the looper's work, on the block the other kept. The sum itself is not touched.
extern "C" void moody_process(const Op1fBlock* now) OP1F_NAMED("moody_process");
extern "C" void moody_process(const Op1fBlock* now) {
    if (now->bytes < (u32)BLOCK_LEVEL_6) return;
    u32 began = cycles_now();
    int* memory = ring;
    if (memory == 0) {
        memory = (int*)op1f_memory(&op1f_card_moody, ASK_MEMORY);
        if (memory == 0) {                                // the base calls no stage before its memory: never, but kept safe
            unready = unready + 1u;
            return;
        }
        ring = memory;
    }
    MoodyKnobs knobs;
    knobs.on = (int)set_on;
    u32 moves = set_moves;
    knobs.clock = (int)(moves & 15u);
    knobs.speed = (int)((moves >> MOVES_SPEED) & 15u);
    knobs.way = (int)((moves >> MOVES_WAY) & 3u);
    knobs.amount = (int)((moves >> MOVES_AMOUNT) & 127u) - MOODY_AMOUNT_MOST;
    knobs.grain = (int)((moves >> MOVES_GRAIN) & 127u);
    knobs.pace = (int)((moves >> MOVES_PACE) & 127u);
    knobs.sense = (int)set_sense;
    knobs.length = (int)set_length;
    knobs.mix = (int)set_mix;
    knobs.down = red_down;                                // the input function sets `down` before it counts the press
    knobs.presses = red_presses;
    knobs.place = (int)set_place;
    knobs.apart = 1;
    u32 sync = set_sync;
    knobs.period = (sync & 1u) ? now->period : 0u;       // the unit's tempo, as the base says it with every block
    if (now->period < period_least) period_least = now->period;
    if (now->period > period_most) period_most = now->period;
    knobs.division = (int)((sync >> SYNC_DIVISION) & 15u);
    knobs.step_note = (int)((sync >> SYNC_STEP) & 7u);
    knobs.grain_note = (int)((sync >> SYNC_GRAIN) & 7u);
    u32 colour = set_colour;
    knobs.dirt = (int)(colour & 127u);
    knobs.smear = (int)((colour >> COLOUR_SMEAR) & 127u);
    knobs.depth = (int)((colour >> COLOUR_DEPTH) & 127u);
    if (resting) {                                        // without what took too long, until the page has let go of it too
        if (knobs.dirt == 0 && knobs.smear == 0 && (resting == 1u || knobs.way == MOODY_TAPE)) resting = 0;
        if (resting == 2u) knobs.way = MOODY_TAPE;
        knobs.dirt = knobs.smear = 0;
    }
    if (feed_count == fed_seen) for (u32 i = 0; i < (u32)FRAMES; ++i) feed_left[i] = feed_right[i] = 0;   // no block was kept: none comes in
    fed_seen = feed_count;
    moody_block(&moody, memory, &knobs, feed_left, feed_right, FRAMES);
    made_cut = moody.cut;
    made_quiet = moody.state == (u32)MOODY_OFF && moody.play_gain == 0 && moody.cut == 0 ? 1u : 0u;
    made_count = feed_count;
    made_beats = made_beats + 1u;
    blocks = blocks + 1u;
    u32 took = cycles_now() - began;
    cost_sum = cost_sum + took;
    cost_calls = cost_calls + 1u;
    if (took > cost_most) cost_most = took;
    if (took > cost_ever) cost_ever = took;
    if (++over_blocks >= (u32)COST_SPAN) over_blocks = over_calls = 0;
    if (took > (u32)COST_REST && (moody.grain_gain != 0 || knobs.dirt != 0 || knobs.smear != 0) && !resting && ++over_calls >= (u32)COST_CALLS) {
        // First the dirt and the smear go, and the way of playing stays; only where they were not on, the way.
        over_calls = 0;
        resting = knobs.dirt != 0 || knobs.smear != 0 ? 1u : 2u;
        rest_cost = took;
        rest_way = resting == 1u ? (u32)REST_COLOURS : moody.way;
        rests = rests + 1u;
    }
}

// ---------------------------------------------------------------- the sequencer: the switch, nothing more

extern "C" void moody_tick(const Op1fTick* now) OP1F_NAMED("moody_tick");
extern "C" void moody_tick(const Op1fTick* now) {
    if (now->host < (u32)HOSTS) ticks[now->host] = ticks[now->host] + 1u;
}

extern "C" void moody_run(unsigned host, unsigned how) OP1F_NAMED("moody_run");
extern "C" void moody_run(unsigned host, unsigned how) {
    if (host >= (u32)HOSTS) return;
    if (how == (u32)OP1F_RUN_ON) runs[host] = runs[host] + 1u;
    else stops[host] = stops[host] + 1u;
}

extern "C" void moody_shown(unsigned where, unsigned how) OP1F_NAMED("moody_shown");
extern "C" void moody_shown(unsigned where, unsigned how) {
    shown_where = where;
    shown_how = how;
}

// ---------------------------------------------------------------- the knobs, on the thread that handles keys

// While its page is the one on the screen it takes the four knobs' turns, presses and clicks, so that nothing moves
// unseen; every other key goes on (the sequencer's key switches it on and off, the keyboard plays). The red knob's
// coming up is taken wherever it comes: its going down was. A click is what the base makes of a knob pressed and
// let go without a turn.
extern "C" int moody_input(const Op1fInput* e) OP1F_NAMED("moody_input");
extern "C" int moody_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_2) return 0;
    u32 knob_key = (e->key >= (u32)PRESS0 && e->key < (u32)(PRESS0 + KNOBS)) || (e->key >= (u32)CLICK0 && e->key < (u32)(CLICK0 + KNOBS));
    if (e->what == (u32)OP1F_UP) {
        if (e->key == (u32)PRESS_RED) { red_down = 0; return 1; }
        return e->mine && knob_key ? 1 : 0;
    }
    if (!e->mine) return 0;
    if (e->what == (u32)OP1F_TURN) {
        if (e->key >= (u32)KNOBS) return 0;
        if (e->shift) turned_shift[e->key] = turned_shift[e->key] + (u32)e->turn;
        else turned[e->key] = turned[e->key] + (u32)e->turn;   // 1024 a step; more than 0 is up
        return 1;
    }
    if (!knob_key) return 0;
    if (e->key == (u32)PRESS_RED) {
        red_down = 1;
        red_presses = red_presses + 1u;
    } else if (e->key == (u32)CLICK_THIRD) {
        way_clicks = way_clicks + 1u;
    } else if (e->key == (u32)CLICK_SECOND) {
        sync_clicks = sync_clicks + 1u;
    }
    return 1;
}

// ---------------------------------------------------------------- the frame function, on the display thread

static struct {
    u32 started, start_ms, frames, stood;
    u32 on[HOSTS];                                        // the sequencer of each instrument: taken as on
    u32 host;                                             // the instrument the unit is on, or was on last
    u32 pending[HOSTS], stop_ms[HOSTS];                   // a stop not yet settled, and when it came
    u32 here_ms[HOSTS];                                   // since when the unit has been on that instrument
    u32 runs[HOSTS], stops[HOSTS], ticks[HOSTS];          // the counts as last seen
    u32 taken[KNOBS], taken_shift[KNOBS];
    u32 clock, length, speed, mix;                        // the length and the speed are the tape's
    u32 way, clicks_seen, grain, pace, sense, place;
    u32 depth, dirt, smear;                               // the mask's variance; the dirt, the smear
    u32 sync, sync_seen, division, step_note, grain_note; // in time with the tempo: that it is, and what is chosen then
    int amount;
    u32 rests_seen, rested;                               // the stage went back to the plain loop: said until the way is chosen again
    u32 stage, stage_said, lines;
    u32 cost_frames, cost_mean, cost_most, feed_most;     // the stages' cycles of the last second, for the page
    u32 period_least, period_most;                        // and the tempo's word of that second
    u32 page_cost, page_most;                             // the cycles the page's last frame took, and the most a frame took
} state;

static const unsigned BLACK = OP1F_COLOUR(0x00, 0x00, 0x00);
static const unsigned GREY = OP1F_COLOUR(0xa3, 0xa7, 0xb3);
static const unsigned RED = OP1F_COLOUR(0xf2, 0x3a, 0x1c);
static const unsigned DIM = OP1F_COLOUR(0x50, 0x54, 0x5c);

static const char* const HOST_NAME[HOSTS] = { "the synth", "the drum" };

// A line of the log about the switch, the first SAID_MOST of them.
static void say(int line, const char* words, u32 host) {
    if (state.lines >= (u32)SAID_MOST) return;
    ++state.lines;
    op1f_log(3, LOG_FILE, line, words, HOST_NAME[host]);
}

// Whether each instrument's sequencer is on (the top of this file says how it is told), and with it the looper.
static void take_switch(const Op1fFrame* now) {
    u32 how = shown_how, where = shown_where;
    for (u32 h = 0; h < (u32)HOSTS; ++h) {
        u32 r = runs[h], s = stops[h], t = ticks[h];
        u32 ticked = t != state.ticks[h];
        u32 here = now->mode == h || (now->mode == (u32)MODE_SEQUENCER && (how & (u32)OP1F_SHOWN_UP) && where == h);
        if (!here) state.here_ms[h] = now->ms;
        else state.host = h;                              // the looper goes with the instrument the unit is on
        if (r != state.runs[h]) {
            state.runs[h] = r;
            state.pending[h] = 0;
            if (!state.on[h]) say(1, "moody: switched on for %s", h);
            state.on[h] = 1;
        }
        if (s != state.stops[h]) {
            state.stops[h] = s;
            if (state.on[h]) {
                if (!state.pending[h]) say(2, "moody: a stop for %s: on until it is seen to be off", h);
                state.pending[h] = 1;
                state.stop_ms[h] = now->ms;
            }
        }
        if (state.pending[h]) {
            u32 since = now->ms - state.stop_ms[h];
            if (since >= (u32)STOP_QUIET_MS && ticked) {
                state.pending[h] = 0;
                say(3, "moody: ticked again for %s: still on", h);
            } else if (since >= (u32)STOP_WAIT_MS && here && now->ms - state.here_ms[h] >= (u32)STOP_WAIT_MS) {
                state.pending[h] = 0;
                state.on[h] = 0;
                say(4, "moody: no tick for %s while the unit is on it: off", h);
            }
        } else if (ticked && !state.on[h]) {
            state.on[h] = 1;
            say(5, "moody: ticked for %s: on", h);
        }
        state.ticks[h] = t;
        if ((how & (u32)OP1F_SHOWN_UP) && where == h) {    // its page says it itself
            u32 on = how & (u32)OP1F_SHOWN_OFF ? 0u : 1u;
            if (on != state.on[h]) say(on ? 6 : 7, on ? "moody: its page says on for %s" : "moody: its page says off for %s", h);
            state.on[h] = on;
            state.pending[h] = 0;
        }
    }
    set_on = state.on[0] | state.on[1];
    set_host = state.host;
}

static u32 moved(u32 value, int steps, int most) {
    return (u32)moody_held((int)value + steps, 0, most);
}

// The knobs turned while the page is up: whole steps taken, what is left of a step waits. The third and the red
// knob turn the tape's length and speed, or stretched the grain and the amount, or in bursts the pace and the
// sense, or masked the variance and the sense. With shift held the blue one turns the dirt, the second the smear,
// the third (as a tape) the part's place; the red one's turns with shift are let go. And the clicks that choose
// the way: each new one is the next way.
static void take_turns(u32 up) {
    int steps[KNOBS], shifted[KNOBS];
    for (u32 k = 0; k < (u32)KNOBS; ++k) {
        if (!up) {                                        // nothing waits for a page that is not up
            state.taken[k] = turned[k];
            state.taken_shift[k] = turned_shift[k];
            steps[k] = shifted[k] = 0;
            continue;
        }
        int waiting = (int)(turned[k] - state.taken[k]);
        steps[k] = waiting / 1024;
        state.taken[k] += (u32)(steps[k] * 1024);
        waiting = (int)(turned_shift[k] - state.taken_shift[k]);
        shifted[k] = waiting / 1024;
        state.taken_shift[k] += (u32)(shifted[k] * 1024);
    }
    u32 clicks = way_clicks;
    if (clicks != state.clicks_seen) {
        if (up) {
            for (u32 c = clicks - state.clicks_seen; c != 0; --c) state.way = state.way + 1u < (u32)MOODY_WAYS ? state.way + 1u : 0u;
            state.rested = 0;
        }
        state.clicks_seen = clicks;
    }
    u32 synced = sync_clicks;                             // a click of the second knob: in time, or free again
    if (synced != state.sync_seen) {
        if (up && ((synced - state.sync_seen) & 1u)) state.sync ^= 1u;
        state.sync_seen = synced;
    }
    u32 gone = rests;
    if (gone != state.rests_seen) {                       // the stage let go of what took too long: here too
        state.rests_seen = gone;
        if (rest_way == (u32)REST_COLOURS) state.dirt = state.smear = 0;
        else state.way = WAY_TAPE;
        state.rested = 1;
    }
    state.dirt = moved(state.dirt, shifted[KNOB_BLUE] * STEP, MOODY_PERCENT);
    state.smear = moved(state.smear, shifted[KNOB_SECOND] * STEP, MOODY_PERCENT);
    if (shifted[KNOB_BLUE] != 0 || shifted[KNOB_SECOND] != 0) state.rested = 0;
    state.mix = moved(state.mix, steps[KNOB_BLUE] * STEP, MOODY_PERCENT);
    state.clock = moved(state.clock, steps[KNOB_SECOND], MOODY_CLOCKS - 1);
    if (state.way == (u32)WAY_TAPE) {
        if (state.sync) {                                 // a step of the knob is the next length, of those that fit
            int most = moody.division_most;
            if (most >= 0 && state.division > (u32)most) state.division = (u32)most;
            state.division = moved(state.division, steps[KNOB_THIRD], MOODY_DIVISIONS - 1);
        } else state.length = moved(state.length, steps[KNOB_THIRD] * STEP, MOODY_PERCENT);
        state.speed = moved(state.speed, steps[KNOB_RED], MOODY_SPEEDS - 1);
        state.place = moved(state.place, shifted[KNOB_THIRD] * STEP, MOODY_PERCENT);
    } else if (state.way == (u32)WAY_STRETCH) {
        if (state.sync) state.grain_note = moved(state.grain_note, steps[KNOB_THIRD], MOODY_NOTES - 1);
        else state.grain = moved(state.grain, steps[KNOB_THIRD] * STEP, MOODY_PERCENT);
        state.amount = moody_held(state.amount + steps[KNOB_RED], -MOODY_AMOUNT_MOST, MOODY_AMOUNT_MOST);
    } else if (state.way == (u32)WAY_BURST) {
        if (state.sync) state.step_note = moved(state.step_note, steps[KNOB_THIRD], MOODY_NOTES - 1);
        else state.pace = moved(state.pace, steps[KNOB_THIRD] * STEP, MOODY_PERCENT);
        state.sense = moved(state.sense, steps[KNOB_RED] * STEP, MOODY_PERCENT);
    } else {
        state.depth = moved(state.depth, steps[KNOB_THIRD] * STEP, MOODY_PERCENT);
        state.sense = moved(state.sense, steps[KNOB_RED] * STEP, MOODY_PERCENT);
    }
    set_length = state.length;
    set_mix = state.mix;
    set_sense = state.sense;
    set_place = state.place;
    set_colour = state.dirt | (state.smear << COLOUR_SMEAR) | (state.depth << COLOUR_DEPTH);
    set_sync = state.sync | (state.division << SYNC_DIVISION) | (state.step_note << SYNC_STEP) | (state.grain_note << SYNC_GRAIN);
    set_moves = state.clock | (state.speed << MOVES_SPEED) | (state.way << MOVES_WAY) | ((u32)(state.amount + MOODY_AMOUNT_MOST) << MOVES_AMOUNT)
              | (state.grain << MOVES_GRAIN) | (state.pace << MOVES_PACE);
}

// A whole number of 0 to 99999 as text, with no division. Answers the text's end.
static char* number_text(char* out, u32 n) {
    static const u32 TENS[4] = { 10000, 1000, 100, 10 };
    u32 any = 0;
    for (u32 i = 0; i < 4u; ++i) {
        u32 digit = 0;
        while (n >= TENS[i]) { n -= TENS[i]; ++digit; }
        if (digit || any) { *out++ = (char)('0' + digit); any = 1; }
    }
    *out++ = (char)('0' + n);
    *out = 0;
    return out;
}

static char* words(char* out, const char* text) {
    while (*text) *out++ = *text++;
    *out = 0;
    return out;
}

// A tempo's word as beats a minute with one place behind the point: 60 x 44100 x 2^18 x 10 / 96 over the word,
// both taken down by 32 so that it fits.
static char* tempo_text(char* out, u32 period) {
    u32 d = period >> 5;
    if (d == 0 || period == 0xffffffffu) return words(out, "NONE");
    u32 tenths = moody_over(2257920000u + (d >> 1), d), whole = moody_over(tenths, 10u);   // to the nearest tenth
    out = number_text(out, whole);
    *out++ = '.';
    return number_text(out, tenths - whole * 10u);
}

// A count of cycles in thousands, as text.
static char* thousands_text(char* out, u32 cycles) {
    out = number_text(out, moody_over(cycles + 500u, 1000u));
    return words(out, "K");
}

// A line of the page, in the base's own letters (five pixels and a space), its middle in the middle.
enum { STATUS_Y = 208, CYCLES_Y = 4 };
static void paint_line(void* canvas, const char* text, int y, unsigned colour) {
    int characters = 0;
    while (text[characters]) ++characters;
    op1f_paint_text(canvas, 240 - ((characters ? 6 * characters - 1 : 0) >> 1), y, text, colour, 1);
}

// The page (moody_page.h says what it shows): the four values in the corners, each in its knob's corner; in the
// middle the two discs of lines, what is played and the loop; under them the way of playing, or, where there is
// something to say, a line that says it. With shift held the corners are what the knobs turn then; and a line
// at the top says what the two stages' calls take, in cycles, and the tempo the base says, while that is being
// found out.
static void paint(void* canvas, u32 ms, u32 shift) {
    static const int STIRRED[5] = { 0, 1, 3, 4, 2 };      // the stage's word for a stirred step as the page's
    op1f_paint_box(canvas, 0, 0, 480, 224, BLACK);
    const volatile Moody* m = &moody;                       // the stage's words, read one at a time
    u32 does = m->state, length = m->length, count = m->burst_count, wild = m->burst_wild;
    if (state.stage != (u32)RUNNING && state.stage != (u32)NO_FEED) does = MOODY_OFF;

    char line[96];
    const char* says = 0;
    unsigned colour = RED;
    if (state.stage == (u32)NO_MEMORY) says = "no memory for the loop: moody is off";
    else if (state.stage == (u32)SWITCHED_OFF) {          // with the most cycles a call took: what was too much
        char* out = words(line, "the base switched moody's sound off: ");
        out = thousands_text(out, cost_ever);
        words(out, " cycles in a call");
        says = line;
    }
    else if (state.stage == (u32)NO_FEED) says = "the base does not run moody's part at the instrument: no loop is heard";
    else if (state.stage == (u32)STARTING) { says = "moody is getting ready"; colour = GREY; }
    else if (state.rested) {                              // the stage's own guard: said until the way is chosen again
        char* out = words(line, rest_way == (u32)WAY_BURST ? "back to tape, burst took too long: " : rest_way == (u32)WAY_STRETCH ? "back to tape, stretch took too long: "
                                                                                                    : "dirt and smear off, they took too long: ");
        out = thousands_text(out, rest_cost);
        words(out, " cycles");
        says = line;
    }
    char cycles[96];
    if (shift) {
        char* out = words(cycles, "CYCLES ");
        out = thousands_text(out, state.cost_mean);
        out = words(out, " MEAN ");
        out = thousands_text(out, state.cost_most);
        out = words(out, " MOST ");
        out = thousands_text(out, cost_ever);
        out = words(out, " EVER  IN ");
        out = thousands_text(out, state.feed_most);
        out = words(out, " MOST ");
        out = thousands_text(out, feed_ever);
        out = words(out, "  TEMPO ");                      // the slowest and the fastest of the last second, where they differ
        out = tempo_text(out, state.period_most);
        if (state.period_least != state.period_most) {
            out = words(out, " TO ");
            tempo_text(out, state.period_least);
        }
    }

    PageLook look;
    look.way = state.way == (u32)WAY_STRETCH ? PAGE_STRETCH : state.way == (u32)WAY_BURST ? PAGE_BURST : state.way == (u32)WAY_MASK ? PAGE_MASK : PAGE_TAPE;
    look.does = does == (u32)MOODY_PLAYS ? PAGE_PLAYS : does == (u32)MOODY_LISTENS ? PAGE_LISTENS : PAGE_OFF;
    look.adds = m->dub ? 1 : 0;
    look.mix = (int)state.mix;
    look.clock = (int)state.clock;
    look.length = (int)state.length;
    look.speed = (int)state.speed;
    look.grain = (int)state.grain;
    look.amount = state.amount;
    look.pace = (int)state.pace;
    look.sense = (int)state.sense;
    if (count < 1u) count = 1;
    if (count > (u32)PAGE_SOUNDS) count = PAGE_SOUNDS;
    look.sounds = (int)count;
    for (u32 i = 0; i < (u32)PAGE_SOUNDS; ++i) {          // where each sound begins, as a share of the part played
        u32 at = i < count ? m->burst_at[i] : 0u;
        look.cut[i] = length == 0 || at == 0 ? 0u : at >= length ? 65535u : (u32)page_ratio((int)at, (int)length);
    }
    look.beats = m->burst_beats;
    look.sound = (int)m->burst_now;
    look.stir = STIRRED[wild > 4u ? 0u : wild];
    look.stirs = m->wild_hold != 0 ? 1 : 0;
    look.name = says == 0;
    look.place = (int)state.place;
    look.depth = (int)state.depth;
    look.dirt = (int)state.dirt;
    look.smear = (int)state.smear;
    look.shift = shift ? 1 : 0;
    look.mask = (int)(m->mask_env >> 7);
    look.ms = ms;
    // In time: the length that plays (the longest that fits, where more was asked for), and for the loop's disc how
    // much of all that fits it is, as the length's knob would say it: the root of its share.
    look.sync = (int)state.sync;
    look.division = m->division_now >= 0 ? m->division_now : (int)state.division;
    look.step_note = (int)state.step_note;
    look.grain_note = (int)state.grain_note;
    if (state.sync) {
        static const unsigned char GRAIN_SHOWN[MOODY_NOTES] = { 0, 14, 29, 43, 57, 71, 86, 100 };
        look.grain = GRAIN_SHOWN[state.grain_note < (u32)MOODY_NOTES ? state.grain_note : 0u];
        if (m->division_now >= 0 && m->division_most >= 0) {
            u32 part = MOODY_DIVISION[m->division_now], all = MOODY_DIVISION[m->division_most];
            u32 share = part >= all ? 65535u : (u32)page_ratio((int)part, (int)all), root = 0;
            for (u32 bit = 128u; bit != 0; bit >>= 1) if ((root + bit) * (root + bit) <= share) root += bit;   // 0 to 255
            look.length = (int)((root * 100u + 127u) >> 8);
        }
    }
    page_paint(canvas, &look);
    if (says) paint_line(canvas, says, STATUS_Y, colour);
    if (shift) paint_line(canvas, cycles, CYCLES_Y, DIM);
}

extern "C" void moody_frame(const Op1fFrame* now) OP1F_NAMED("moody_frame");
extern "C" void moody_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!state.started) {                                 // the first frame
        state.started = 1;
        state.start_ms = now->ms;
        state.clock = MOODY_CLOCK_FIRST;
        state.length = MOODY_LENGTH_FIRST;
        state.speed = MOODY_SPEED_FIRST;
        state.mix = MOODY_MIX_FIRST;
        state.grain = MOODY_GRAIN_FIRST;
        state.amount = MOODY_AMOUNT_FIRST;
        state.pace = MOODY_PACE_FIRST;
        state.sense = MOODY_SENSE_FIRST;
        state.depth = MOODY_DEPTH_FIRST;
        state.division = MOODY_DIVISION_FIRST;
        state.step_note = MOODY_STEP_NOTE_FIRST;
        state.grain_note = MOODY_GRAIN_NOTE_FIRST;
        state.here_ms[0] = state.here_ms[1] = now->ms;
    }
    // The page is the pack's to paint whole: said once, the base no longer writes the sequencer's name on it.
    if (!state.stood) state.stood = (u32)op1f_page_stand_in(&op1f_card_moody, ASK_SEQUENCER, 0);

    // The stage: running, or why not. Said on the log when it changes.
    if (state.frames < (u32)READY_FRAMES) ++state.frames;
    u32 stage = op1f_stage(&op1f_card_moody, ASK_STAGE) ? (op1f_stage(&op1f_card_moody, ASK_FEED) || state.frames < (u32)READY_FRAMES ? (u32)RUNNING : (u32)NO_FEED)
              : now->ms - state.start_ms < (u32)READY_MS || state.frames < (u32)READY_FRAMES ? (u32)STARTING
              : op1f_memory(&op1f_card_moody, ASK_MEMORY) == 0 ? (u32)NO_MEMORY : (u32)SWITCHED_OFF;
    state.stage = stage;
    if (stage != state.stage_said && stage != (u32)STARTING) {
        state.stage_said = stage;
        if (stage == (u32)RUNNING) op1f_log(3, LOG_FILE, 10, "moody: its sound stage runs, with %u bytes for the loop", (u32)MOODY_BYTES);
        else if (stage == (u32)NO_FEED) op1f_log(2, LOG_FILE, 13, "moody: the base does not run its stage at the instrument: no loop is heard");
        else if (stage == (u32)NO_MEMORY) op1f_log(2, LOG_FILE, 11, "moody: the base gave no memory for the loop: it does nothing");
        else op1f_log(2, LOG_FILE, 12, "moody: the base does not run its sound stage: it does nothing");
    }

    take_switch(now);
    u32 up = now->page == &op1f_card_moody && (shown_how & (u32)OP1F_SHOWN_UP) ? 1u : 0u;
    take_turns(up);
    if (!up) red_down = 0;                                // no knob is held down for a page that is not up
    // The stage's cycles of the last second or so.
    if (++state.cost_frames >= (u32)COST_FRAMES) {
        u32 sum = cost_sum, calls = cost_calls;
        state.cost_most = cost_most;
        state.feed_most = feed_most;
        feed_most = 0;
        state.period_least = period_least;
        state.period_most = period_most;
        period_least = 0xffffffffu;
        period_most = 0;
        cost_sum = 0;
        cost_calls = 0;
        cost_most = 0;
        state.cost_mean = calls ? moody_over(sum, calls) : 0u;
        state.cost_frames = 0;
    }
    if (up && now->canvas != 0) {                         // and what the page itself takes
        u32 began = cycles_now();
        paint(now->canvas, now->ms, now->shift);
        state.page_cost = cycles_now() - began;
        if (state.page_cost > state.page_most) state.page_most = state.page_cost;
    }
}
