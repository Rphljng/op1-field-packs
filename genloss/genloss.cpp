// genloss, a pack for open-field on the OP-1 Field (OS 1.7.3): a worn tape machine taken apart, as an effect in the
// unit's own lists of effects, through levels 7, 8 and 10 of the base's interface. It changes no place of the firmware
// and names no address of it. Its parts follow what the manual of Chase Bliss's Generation Loss MKII says that pedal's
// parts do; it is not that pedal, and nothing of Chase Bliss's is in it.
//
// What the owner meets:
//   `genloss` in the unit's lists of effects, among the unit's own by name: a sound's (shift and T3) and the master's
//   (on the mixer). Picked, it plays where the unit plays its own effect, and the unit's own key switches it on and
//   off. It stands on the unit's `phone`: a sound saved with it keeps phone's name and four knobs, switched off, so on
//   a unit without the pack, and on the original firmware, that sound plays dry.
//   On T3, its page (genloss_page.h says what it shows: the four values in the corners, a picture of the machine in
//   the middle, its name under it). The four knobs, each 0 to 100 (and on the unit's LFOs):
//     wow       the blue knob: the slow, random swing of the pitch. 25 when picked
//     flutter   the second knob: the quick, random shake of the pitch and the loudness. 20
//     saturate  the third knob: how hot the tape is recorded, each machine in its own way. 35
//     mix       the red knob: from the sound as it came to the tape alone. 100
//   The same knobs with shift held, on the page:
//     high      the blue knob: a high pass, 0 (open) to 100 (1 kHz). 0
//     low       the second knob: a low pass, 100 (open) to 0 (400 Hz). 100
//     failure   the third knob: crackle, crinkles, snags and drops, 0 to 100. 0
//     hiss      the red knob: the tape's own noise, 0 (none) to 100. 0
//   A knob clicked (pressed and let go without a turn), on the page:
//     model     the red knob: the next machine: vhs, vhs 3, porta, cam, dict, toy, cassette, reel, and round
//               again; with shift held the one before. porta when picked. (off and slow, which earlier versions had in the round,
//               play on in a sound kept with them; a click leaves them)
//     fails     the third knob, failure's: which of failure's kinds play: all of them; the drops alone (the
//               moments of silence); all but the drops (the crackle, the pops, the crinkles, the snags); none,
//               which leaves failure doing nothing; and round again; with shift held the one before
//   A knob pushed down, on the page:
//     a fault   the blue knob: a fault of the tape made by hand, whatever failure says: the pitch bent down or up
//               for a moment, a scratchy gap in the sound, or both, a different one each time; held down, more
//               of them follow
//   These six are the pack's own, kept with the sound (level 7: a member `genloss_more` in the sound's file, written
//   when the unit saves the sound), with the master in the base's store, and with a wagon of a train.
//
// The sound itself is in genloss_core.h, which says how it is made; the same file runs on a computer
// (tests/genloss_host.cpp), so the tape can be heard before it goes onto a unit.
//
// Switched off, the effect is still called (the flag OP1F_EFFECT_TAILS) and does one thing: it notes that the tape
// stood still, so that the next block that plays starts the tape anew and nothing old comes out of its line.
//
// The threads: `process` runs on the audio thread and reads a place's four own values as one word; the input function
// (the key thread) only adds a turn or a click to a count; everything else is the frame function's, on the display thread.
// The page's code follows open-field's example pack `crush` (examples/crush/crush.cpp).

#include "build_r6e_card.h"
#include "genloss_core.h"
#include "genloss_page.h"

enum { EFFECT = 0, BLOCK_LEVEL_8 = 44, FRAME_LEVEL_4 = 40, INPUT_LEVEL_2 = 36, VALUES = 4, SAID_MOST = 16, PERCENT = 100 };
enum { WOW = 0, FLUTTER = 1, SATURATE = 2, MIX = 3 };
// The working memory of one place the effect plays at: the recipe asks exactly this.
enum { STATE_BYTES = 67916 };
static_assert(sizeof(Tape) == STATE_BYTES, "the recipe's state_bytes is the tape's size");

// The pack's own card, written by tools/pack_build.py from its recipe.
extern "C" const Op1fCard op1f_card_genloss OP1F_NAMED("op1f_card_genloss");

// ---------------------------------------------------------------- the five values of the pack's own

// A place's high, low, failure, hiss, model and fails in one word, so that the audio thread reads them whole: six bits
// each for the first four (they go by twos: half of each is kept), four for the model, two for the fails, and
// MORE_SET. A word of 0 is "not known": the first values.
enum { PLACES_UNIT = 17, WAGONS = 64, PLACES = PLACES_UNIT + WAGONS };
enum { HIGH_FIRST = 0, LOW_FIRST = 100, FAILURE_FIRST = 0, MODEL_FIRST = 2, HISS_FIRST = 0, FAILS_FIRST = 0 };
enum { HIGH_AT = 0, LOW_AT = 6, FAILURE_AT = 12, HISS_AT = 18, MODEL_AT = 24, FAILS_AT = 28 };
// The fails, in the order the clicks go: drops and snags, drops alone, snags alone, neither.
enum { FAILS = 4, FAILS_BOTH = 0, FAILS_DROPS = 1, FAILS_SNAGS = 2, FAILS_NEITHER = 3 };
static const u32 MORE_SET = 0x80000000u;
static volatile u32 more[PLACES];

static inline u32 more_word(u32 high, u32 low, u32 failure, u32 model, u32 hiss, u32 fails) {
    return MORE_SET | ((high >> 1) << HIGH_AT) | ((low >> 1) << LOW_AT) | ((failure >> 1) << FAILURE_AT) | ((hiss >> 1) << HISS_AT)
         | (model << MODEL_AT) | (fails << FAILS_AT);
}
static inline u32 more_known(u32 word) {
    return word & MORE_SET ? word : more_word(HIGH_FIRST, LOW_FIRST, FAILURE_FIRST, MODEL_FIRST, HISS_FIRST, FAILS_FIRST);
}
// One of the four that go from 0 to 100, out of a word.
static inline u32 more_percent(u32 word, u32 at) {
    return ((word >> at) & 63u) << 1;
}
// Where a place's word is: a sound's slot or the master, then the wagons; PLACES for a place that has none.
static inline u32 more_at(u32 place) {
    if (place < (u32)PLACES_UNIT) return place;
    if (place >= (u32)OP1F_PLACE_HOSTED && place < (u32)OP1F_PLACE_HOSTED + (u32)WAGONS) return (u32)PLACES_UNIT + place - (u32)OP1F_PLACE_HOSTED;
    return PLACES;
}

// ---------------------------------------------------------------- the tape, on the audio thread

// What `shown` was told last: single words, written by `shown`, read by the frame function, the input function and
// `process`. And what the tape of the place on the page did, for the page's picture (genloss_page.h's word): written
// by `process` alone, read by the frame function.
static volatile u32 shown_where, shown_how;
static volatile u32 heard;
// The blue knob is held down on the page: 1 while it is. Written by the input function, and by the frame function
// when the page is no longer up; read by `process`.
static volatile u32 pushed;

extern "C" void genloss_process(const Op1fEffectBlock* now) OP1F_NAMED("genloss_process");
extern "C" void genloss_process(const Op1fEffectBlock* now) {
    if (now->bytes < (u32)BLOCK_LEVEL_8 || now->state == 0) return;
    Tape* tape = (Tape*)now->state;
    if (!now->on) {                                       // switched off: the tape stands still, the sound goes by
        tape->live = 0;
        return;
    }
    if (now->fresh) tape->live = 0;                       // made anew: the next line starts the tape
    const int* v = now->values;
    if (v == 0) return;
    u32 at = more_at(now->place);
    u32 word = more_known(at < (u32)PLACES ? more[at] : 0u);
    u32 fails = (word >> FAILS_AT) & 3u;
    TapeKnobs knobs = { v[WOW], v[FLUTTER], v[SATURATE], v[MIX],
                        (int)more_percent(word, HIGH_AT), (int)more_percent(word, LOW_AT), (int)more_percent(word, FAILURE_AT),
                        (int)((word >> MODEL_AT) & 15u), (int)more_percent(word, HISS_AT),
                        fails == (u32)FAILS_SNAGS || fails == (u32)FAILS_NEITHER, fails == (u32)FAILS_DROPS || fails == (u32)FAILS_NEITHER, 0 };
    bool on_page = (shown_how & (u32)OP1F_SHOWN_UP) && at == more_at(shown_where);
    knobs.push = on_page && pushed;                       // the blue knob pushed down: for the place on the page alone
    u32 drop_was = tape->drop_left, snag_was = tape->snag_left, bend_was = tape->push_part;
    tape_block(tape, now->left, now->right, now->frames, &knobs);
    if (on_page) {                                        // what its tape did, for the picture
        u32 said = heard;
        bool snagged = tape->snag_left > snag_was || (tape->push_part && !bend_was);   // a bend made by hand is one to the page
        u32 snags = (said & (u32)PAGE_HEARD_SNAGS) + (snagged ? 0x100u : 0u);
        u32 drops = (said & (u32)PAGE_HEARD_DROPS) + (tape->drop_left > drop_was ? 0x10000u : 0u);
        u32 blocks = ((said >> PAGE_HEARD_BLOCKS_AT) + 1u) << PAGE_HEARD_BLOCKS_AT;
        heard = blocks | (drops & (u32)PAGE_HEARD_DROPS) | (snags & (u32)PAGE_HEARD_SNAGS) | (tape->drop_left ? (u32)PAGE_HEARD_DROP : 0u);
    }
}

// ---------------------------------------------------------------- what the base tells, outside the frame function

extern "C" void genloss_shown(unsigned where, unsigned how) OP1F_NAMED("genloss_shown");
extern "C" void genloss_shown(unsigned where, unsigned how) {
    shown_where = where;
    shown_how = how;
}

// The places whose kept values are to be read (again): a bit each, the unit's places in the first word, the wagons in
// the two after. Written by `changed` (the display thread, outside the frame function) and by the frame function.
static volatile u32 to_read[3];

extern "C" void genloss_changed(unsigned where, unsigned which, unsigned how) OP1F_NAMED("genloss_changed");
extern "C" void genloss_changed(unsigned where, unsigned which, unsigned how) {
    (void)how;
    if (where == (u32)OP1F_KEEP_SYNTH && which < 8u) to_read[0] = to_read[0] | (1u << which);
    else if (where == (u32)OP1F_KEEP_DRUM && which < 8u) to_read[0] = to_read[0] | (1u << (8u + which));
    else if (where == (u32)OP1F_KEEP_MASTER) to_read[0] = to_read[0] | (1u << 16);
    else if (where == (u32)OP1F_KEEP_HOSTED && which < (u32)WAGONS) to_read[1 + (which >> 5)] = to_read[1 + (which >> 5)] | (1u << (which & 31u));
}

// The knobs turned with shift held while the page is up: what the key thread has counted, 1024 a step. And the third
// and the red knob's clicks: one more for a click, one less for a click with shift held. Only the input function
// writes them; the frame function keeps what it has taken of them beside.
static volatile u32 turned[VALUES];
enum { CLICKS = 2, CLICK_FAILS = 0, CLICK_MODEL = 1 };
static volatile u32 clicked[CLICKS];
enum { CLICK_GREY = 56, CLICK_RED = 57 };                 // the firmware's keys for a knob pressed and let go, not turned
enum { PRESS_BLUE = 61 };                                 // and for the blue knob going down and coming up

extern "C" int genloss_input(const Op1fInput* e) OP1F_NAMED("genloss_input");
extern "C" int genloss_input(const Op1fInput* e) {
    if (e->bytes < (u32)INPUT_LEVEL_2) return 0;
    if (e->key == (u32)PRESS_BLUE && e->what == (u32)OP1F_UP) {   // let go, wherever the page is by now (the up of a
        pushed = 0;                                               // down that was taken comes here whatever is shown)
        return 1;
    }
    if (!(shown_how & (u32)OP1F_SHOWN_UP)) return 0;      // not this effect's page: the event is the unit's
    if (e->what == (u32)OP1F_TURN) {
        if (!e->shift || e->key >= (u32)VALUES) return 0; // a knob alone is the unit's: the effect's own value
        turned[e->key] = turned[e->key] + (u32)e->turn;
        return 1;
    }
    if (e->key == (u32)PRESS_BLUE) {                      // pushed down, with shift or without
        pushed = 1;
        return 1;
    }
    if (e->key != (u32)CLICK_GREY && e->key != (u32)CLICK_RED) return 0;
    u32 which = e->key == (u32)CLICK_RED ? CLICK_MODEL : CLICK_FAILS;
    if (e->what == (u32)OP1F_DOWN) clicked[which] = clicked[which] + 1u;
    else if (e->what == (u32)OP1F_DOWN_SHIFT) clicked[which] = clicked[which] - 1u;
    return 1;                                             // the click's up too
}

// ---------------------------------------------------------------- the frame function's work, on the display thread

static const char LOG_FILE[] = "op1f/genloss.cpp";         // the log shows "genloss"
static const char KEPT[] = "genloss_more";
// The machines' names on the page. `off` and `slow` are in no round but may be kept with a sound.
static const char MODELS[TAPE_MODELS][12] = { "NO MODEL", "VHS", "PORTA", "SLOW", "DICT", "TOY", "REEL", "VHS 3", "CAM", "CASSETTE" };
// The order the clicks go through the machines, which is the order of the pedal's models, and where each machine
// is in it. off and slow are in no round. A sound kept with slow stands at porta's place, so a click goes on to
// cam or back to vhs 3; one kept with off stands at the reel's, the last, so a click goes on to vhs or back to
// cassette.
enum { MODEL_ROUND = 8 };
static const unsigned char MODEL_ORDER[MODEL_ROUND] = { 1, 7, 2, 8, 4, 5, 9, 6 };
static const unsigned char MODEL_PLACE[TAPE_MODELS] = { 7, 0, 2, 2, 4, 5, 7, 1, 3, 6 };
enum { STEP = 2, READS_A_FRAME = 4, TEXT_ROOM = 48 };

static struct {
    u32 started;
    u32 said, lines;                                      // what the last line about the page said; how many such lines
    u32 taken[VALUES];                                    // how much of `turned` the frame function has taken
    u32 clicks[CLICKS];                                   // and of `clicked`
    u32 write, write_at;                                  // a place's values are to be written: 1, and where its word is
    u32 refused;                                          // lines said about a write the base refused
    u32 stood;                                            // the base was told that the page is the pack's alone: no name on it
    char text[TEXT_ROOM];
} page;

// A whole number of 0 to 999 as text, with no division. Answers the text's end.
static char* number_text(char* out, u32 n) {
    u32 hundreds = 0, tens = 0;
    while (n >= 100u) { n -= 100u; ++hundreds; }
    while (n >= 10u) { n -= 10u; ++tens; }
    if (hundreds) *out++ = (char)('0' + hundreds);
    if (hundreds || tens) *out++ = (char)('0' + tens);
    *out++ = (char)('0' + n);
    *out = 0;
    return out;
}

static const char* place_said(u32 where, char* out) {
    if (where == (u32)OP1F_PLACE_MASTER) return "the master";
    const char* host = where >= (u32)OP1F_PLACE_HOSTED ? "wagon " : where >= (u32)OP1F_PLACE_DRUM ? "drum " : "synth ";
    u32 at = 0;
    while (host[at]) { out[at] = host[at]; ++at; }
    number_text(out + at, where >= (u32)OP1F_PLACE_HOSTED ? where - (u32)OP1F_PLACE_HOSTED : (where & 7u) + 1u);
    return out;
}

// A line when the page comes onto the screen, goes, or the effect is switched on or off under it: the first sixteen.
static void say_page(u32 how, u32 where) {
    u32 up = how & (u32)OP1F_SHOWN_UP, off = how & (u32)OP1F_SHOWN_OFF;
    u32 said = up ? (up | off | ((where & 127u) << 4)) : 0u;
    if (said == page.said) return;
    page.said = said;
    if (++page.lines > (u32)SAID_MOST) return;
    char place[16];
    if (up) op1f_log(3, LOG_FILE, 1, "genloss: its page is on the screen for %s, switched %s", place_said(where, place), off ? "off" : "on");
    else op1f_log(3, LOG_FILE, 2, "genloss: its page is no longer on the screen");
}

// Where the base keeps the values of the place whose word is at `at`: level 7's `where` and `which`.
static void kept_place(u32 at, u32* where, u32* which) {
    if (at < 8u) { *where = OP1F_KEEP_SYNTH; *which = at; }
    else if (at < 16u) { *where = OP1F_KEEP_DRUM; *which = at - 8u; }
    else if (at == 16u) { *where = OP1F_KEEP_MASTER; *which = 0; }
    else { *where = OP1F_KEEP_HOSTED; *which = at - (u32)PLACES_UNIT; }
}

// The kept text, a list of six whole numbers ("[0,100,34,2,10,0]": high, low, failure, model, hiss, fails), as a word;
// 0 for a text that is not one. Version 2 wrote four and version 3 five: such a list is one with no hiss, and with
// drops and snags.
enum { KEPT_NUMBERS = 6, KEPT_LEAST = 4 };
static u32 word_of(const char* text) {
    u32 number[KEPT_NUMBERS] = { 0, 0, 0, 0, HISS_FIRST, FAILS_FIRST }, count = 0;
    const char* p = text;
    while (*p == ' ') ++p;
    if (*p++ != '[') return 0;
    for (;;) {
        while (*p == ' ') ++p;
        if (*p < '0' || *p > '9' || count == (u32)KEPT_NUMBERS) return 0;
        u32 n = 0;
        while (*p >= '0' && *p <= '9') { n = n * 10u + (u32)(*p++ - '0'); if (n > 999u) return 0; }
        number[count++] = n;
        while (*p == ' ') ++p;
        if (*p == ',') { ++p; continue; }
        break;
    }
    if (*p != ']' || count < (u32)KEPT_LEAST) return 0;
    if (number[0] > (u32)PERCENT || number[1] > (u32)PERCENT || number[2] > (u32)PERCENT || number[3] >= (u32)TAPE_MODELS
        || number[4] > (u32)PERCENT || number[5] >= (u32)FAILS) return 0;
    return more_word(number[0], number[1], number[2], number[3], number[4], number[5]);
}

static void text_of(u32 word, char* out) {
    *out++ = '[';
    out = number_text(out, more_percent(word, HIGH_AT)); *out++ = ',';
    out = number_text(out, more_percent(word, LOW_AT)); *out++ = ',';
    out = number_text(out, more_percent(word, FAILURE_AT)); *out++ = ',';
    out = number_text(out, (word >> MODEL_AT) & 15u); *out++ = ',';
    out = number_text(out, more_percent(word, HISS_AT)); *out++ = ',';
    out = number_text(out, (word >> FAILS_AT) & 3u); *out++ = ']';
    *out = 0;
}

// The places told of: each one's kept values read into its word, a few a frame. A place with none gets the first
// values; one the base cannot answer for yet stays to be read.
static void read_kept() {
    u32 reads = 0;
    for (u32 w = 0; w < 3u && reads < (u32)READS_A_FRAME; ++w) {
        u32 bits = to_read[w];
        for (u32 b = 0; b < 32u && bits != 0 && reads < (u32)READS_A_FRAME; ++b) {
            if (!(bits & (1u << b))) continue;
            bits &= ~(1u << b);
            u32 at = w == 0 ? b : (u32)PLACES_UNIT + ((w - 1u) << 5) + b;
            if (at >= (u32)PLACES) { to_read[w] = to_read[w] & ~(1u << b); continue; }
            u32 where, which;
            kept_place(at, &where, &which);
            int got = op1f_value_get(&op1f_card_genloss, where, which, KEPT, page.text, sizeof page.text);
            ++reads;
            if (got == OP1F_NOT_NOW) continue;            // asked again at the next frame
            to_read[w] = to_read[w] & ~(1u << b);
            if (page.write && page.write_at == at) continue;   // the owner has just turned it: what is here is newer
            more[at] = got > 0 ? word_of(page.text) : 0u;
        }
    }
}

// A place in a round of `round`, `steps` on: from the last to the first, and the other way.
static u32 round_on(u32 place, int steps, int round) {
    int next = (int)place + tape_held(steps, -round, round);
    while (next >= round) next -= round;
    while (next < 0) next += round;
    return (u32)next;
}

// The knobs turned with shift held and the two knobs' clicks: the shown place's values moved, and noted to be
// written. A click goes to the next of its round and from the last to the first; with shift held, the other way.
static void take_turns(u32 where) {
    u32 at = more_at(where);
    int steps[VALUES], clicks[CLICKS];
    u32 any = 0;
    for (u32 k = 0; k < (u32)CLICKS; ++k) {
        clicks[k] = (int)(clicked[k] - page.clicks[k]);
        page.clicks[k] += (u32)clicks[k];
        any |= (u32)clicks[k];
    }
    for (u32 k = 0; k < (u32)VALUES; ++k) {
        int waiting = (int)(turned[k] - page.taken[k]);
        steps[k] = waiting / 1024;                        // whole steps; what is left of a step waits
        page.taken[k] += (u32)(steps[k] * 1024);
        any |= (u32)steps[k];
    }
    if (!any || at >= (u32)PLACES) return;
    u32 word = more_known(more[at]);
    int high = tape_held((int)more_percent(word, HIGH_AT) + steps[0] * STEP, 0, PERCENT);
    int low = tape_held((int)more_percent(word, LOW_AT) + steps[1] * STEP, 0, PERCENT);
    int failure = tape_held((int)more_percent(word, FAILURE_AT) + steps[2] * STEP, 0, PERCENT);
    int hiss = tape_held((int)more_percent(word, HISS_AT) + steps[3] * STEP, 0, PERCENT);
    u32 model = MODEL_ORDER[round_on(MODEL_PLACE[(word >> MODEL_AT) & 15u], clicks[CLICK_MODEL], MODEL_ROUND)];
    u32 fails = round_on((word >> FAILS_AT) & 3u, clicks[CLICK_FAILS], FAILS);
    u32 next = more_word((u32)high, (u32)low, (u32)failure, model, (u32)hiss, fails);
    if (next == more[at]) return;
    more[at] = next;
    page.write = 1;
    page.write_at = at;
}

// What was turned, handed to the base to keep with the sound. "Not now" is tried again at the next frame.
static void write_kept() {
    if (!page.write) return;
    u32 where, which;
    kept_place(page.write_at, &where, &which);
    text_of(more_known(more[page.write_at]), page.text);
    int answer = op1f_value_set(&op1f_card_genloss, where, which, KEPT, page.text);
    if (answer == OP1F_NOT_NOW) return;
    page.write = 0;
    if (answer != 0 && page.refused++ < 4u) op1f_log(3, LOG_FILE, 3, "genloss: the base did not keep %s (%d)", page.text, answer);
}

// The page: the four knobs' values as the sound plays them and the four the knobs turn with shift held, the machine
// and the fails, handed to genloss_page.h's painting. The picture of a machine that is in no round is the one of the
// place it stands at.
static void paint(void* canvas, u32 where, u32 how, u32 shift, u32 ms) {
    u32 at = more_at(where);
    u32 word = more_known(at < (u32)PLACES ? more[at] : 0u);
    u32 model = (word >> MODEL_AT) & 15u;
    if (model >= (u32)TAPE_MODELS) model = MODEL_FIRST;
    PageLook look;
    for (u32 i = 0; i < (u32)VALUES; ++i) {
        int value = 0;
        look.value[i] = op1f_param_heard(&op1f_card_genloss, EFFECT, where, i, &value) == 0 ? tape_held(value, 0, PERCENT) : -1;   // as the sound plays it
    }
    look.more[0] = (int)more_percent(word, HIGH_AT);
    look.more[1] = (int)more_percent(word, LOW_AT);
    look.more[2] = (int)more_percent(word, FAILURE_AT);
    look.more[3] = (int)more_percent(word, HISS_AT);
    look.picture = MODEL_PLACE[model];
    look.name = MODELS[model];
    look.fails = (int)((word >> FAILS_AT) & 3u);
    look.shift = shift != 0;
    look.off = (how & (u32)OP1F_SHOWN_OFF) != 0;
    look.ms = ms;
    look.heard = heard;
    page_paint(canvas, &look);
}

extern "C" void genloss_frame(const Op1fFrame* now) OP1F_NAMED("genloss_frame");
extern "C" void genloss_frame(const Op1fFrame* now) {
    if (now->bytes < (u32)FRAME_LEVEL_4) return;
    if (!page.started) {                                  // the first frame: every place of the unit's is read once
        page.started = 1;
        to_read[0] = to_read[0] | 0x1ffffu;
    }
    // The page is the pack's to paint whole: said once, the base no longer writes the effect's name on it.
    if (!page.stood) page.stood = (u32)op1f_page_stand_in(&op1f_card_genloss, EFFECT, 0);
    u32 how = shown_how, where = shown_where;
    say_page(how, where);
    read_kept();
    if (how & (u32)OP1F_SHOWN_UP) {
        take_turns(where);
    } else {
        for (u32 k = 0; k < (u32)VALUES; ++k) page.taken[k] = turned[k];   // nothing waits for a page that is not up
        for (u32 k = 0; k < (u32)CLICKS; ++k) page.clicks[k] = clicked[k];
        pushed = 0;                                       // and no knob is held down for it
    }
    if (!now->disk) write_kept();
    if (now->page == &op1f_card_genloss && now->canvas != 0 && (how & (u32)OP1F_SHOWN_UP)) paint(now->canvas, where, how, now->shift, now->ms);
}
