// moody, a small looper that always listens: the part that makes the sound, with nothing of the unit in it.
//
// The same file is compiled into the pack (moody.cpp) and into the programs that run on a computer
// (tests/moody_host.cpp, tests/moody_test.cpp), so that what is heard on the computer is what the unit plays, bit for
// bit.
//
// Its parts follow what the manual of Chase Bliss's MOOD MKII says that pedal's small looper does in its tape mode;
// it is not that pedal, and nothing of Chase Bliss's is in it. Where the manual gives no number (how the sound is
// taken at a low clock, how short the length goes, how quickly the speed moves) the number here is this pack's own.
//
// What it does:
//   the ring    65,536 slots a side, 32-bit words. While it listens, what comes in is written into it, slot after
//               slot, round and round: it always holds what was heard last
//   clock       how many slots a second are written and read, in eleven steps. The ring is always the same number
//               of slots, so the clock is also how long it is: 1 second at the highest step, 32 at the lowest (the
//               pedal's 64000 / clock). A loop made at one clock and played at a lower one is lower and longer; and
//               at a low clock the sound is dull and rough, as little of it is kept
//   the knob    pressed while it listens: the loop plays, from its oldest slot, and nothing more is written. Pressed
//               again and let go at once: it listens again, writing on from where the loop ends. Pressed and held
//               while the loop plays: what comes in is added to the loop under the head for as long (and a short
//               press has added that moment too, which is then the first of what it listens to)
//   length      the part of the loop that is played: all of it at 100, and by the square of the knob below (three
//               quarters at 87, a half at 71, a quarter at 50, a hundredth at 10), a thousandth at the least
//   place       where in the whole loop that part lies: 0 at its start, 100 at its end. Moved while it plays, the
//               head stays on the sound it is on for as long as that is still in the part, and begins the part
//               anew where it is not
//   speed       the loop's speed and way, eight places: back at 4, 2, 1 and a half times; on at a half, 1, 2 and 4
//               times. The head moves to a new speed as a tape does, within a tenth of a second. Adding to the loop
//               is done under the head as it moves: at double speed what is added is an octave lower at the single
//   mix         between the sound as it came and the loop, as a pedal's: 0 the sound alone, 100 the loop alone, 50 a
//               half of each, so a loop made at 50 is as loud as the sound it was made of was heard, and the two
//               together are never louder than one. The sound's share holds for as long as it is switched on,
//               loop or none (at 100 nothing is heard until a loop plays); switched off, and at 0, the sound goes
//               through untouched, to the bit. With `apart` set the block comes back as the loop's share alone,
//               and `cut` says how much the sound is to be taken down by whoever puts the two together
//   stretched   (`stretch`: the pedal's manual names the mode and its two knobs, a slice's size and an amount with a
//               direction; how it is made here is this pack's own, after what its owner hears the pedal do.) The
//               loop is heard as grains: pieces of it that come up and go down, two at a time, each beginning as
//               the one before is at its loudest. Every grain is read forward at the clock, so the pitch is the
//               loop's. Where a grain begins is where the stretch's own head stands, and that head goes through
//               the loop at `amount` of the clock's speed: at all of it every grain goes on where the last one
//               is, and the loop is the loop; at half each piece is heard about twice and the loop takes twice
//               as long; at none the head stands and the same piece comes again and again; under none the head
//               goes backward, so the pieces come in backward order, each still read forward
//   grain       how long a grain lasts: 46 ms at 0, a quarter of the loop as played at 100, by even steps of size
//   amount      -50 to 50: 0 the head stands, 50 it goes on at the clock's speed, -50 backward at it; between,
//               by MOODY_AMOUNT: half the way is about a third of the speed
//               Two grains that read the same place sum to the loop; two that read different places would be
//               quieter where they cross, so the further the amount is from all, the more each is given at the
//               crossing (`bend`: all of it from half the speed down). And the slower the head, the more a grain's beginning is moved off the head by
//               chance, up to an eighth of a grain: so a head that stands does not ring at the grains' rate.
//               The tape goes on beside it at the clock's speed: what is added while stretched lands under the
//               tape's head, as it is played. Back from stretched, the tape's head is where the stretch's stood
//   in bursts   (`way` MOODY_BURST, after the burst mode of Chase Bliss's Bad Mood as its manual tells it: a step is
//               made wherever a sound is found in the loop, up to eight, and the pattern goes through those slices
//               of the loop one after the other; one knob sets a step's size, the other how sensitive an envelope
//               detector is, and what is played louder than its threshold scrambles the pattern. How a sound is
//               told, how long a step is and what scrambled means are this pack's own, the last after what its
//               owner hears the pedal do.) The loop as played is gone through in 256 pieces, a little every block
//               (all of it in three quarters of a second at the most, again and again, so what is added to the
//               loop is found too). A piece's level is its loudest frame, and it rises where a frame is a quarter
//               louder than the level held two pieces before (what is held goes down by an eighth a piece). A
//               sound begins at the first such frame of pieces that rise one after the other, and is as strong as
//               the most a piece of them is above what was held. Rises less than a tenth of a second apart are one
//               sound (so a quick run of notes is one); of more than eight the strongest eight are kept, and what
//               is not an eighth as strong as the strongest is none. A loop in which nothing rises is one sound,
//               from its start. The sounds, in the loop's order, are the steps of a pattern that goes round: one
//               sound, one step, again and again. A step plays its sound from just before its place, forward at
//               the clock, coming up and going down within 3 ms, until the step is over or the next sound of the
//               loop begins
//   pace        0 to 100: how long a step lasts, whatever the sound: an eighth of the loop's time at 50, four times
//               as fast at 100, four times as slow at 0, by even steps of size (MOODY_PACE). The pitch is the loop's
//   sense       0 to 100: how little of what comes in while the pattern plays stirs it. At 0 never: the pattern is
//               always the same. From there the edge comes down: about as loud as the loop's own loudest frame at
//               40, 6 dB less every 7.5 steps, 50 dB under it at 100. A step that begins while what comes in is
//               over the edge, or within 0.15 s after (and one step at the least), plays any of the loop's sounds
//               by chance, at the clock, an octave under it, a fifth over it or an octave over it. What is added
//               to the loop lands under the tape's head, as in the other ways; and for as long as the knob is
//               held to add, nothing stirs the pattern, whatever the sense
//   masked      (`way` MOODY_MASKED: this pack's own, after what its owner wants of the mask mode of Chase Bliss's
//               Bad Mood and the envelope mode of its MOOD together.) The loop plays as the tape does, at the
//               tape's length, place and speed. What comes in over it, once louder than the sense's edge, breaks
//               it, for as long and for a tenth of a second after, in one of two ways (`depth`), and only where
//               the loop is at its loudest: how loud it is of late (its loudest frame, going down by half in
//               64 ms) against the loudest it was (going down by half in 4 s). How far under that it may be and
//               still break is what the depth sets, by its square: a quarter of the way from the middle only
//               what is within half a dB of the loudest, half way what is within 2.5 dB, three quarters of
//               the way what is within 7 dB, at either end all of the loop. Where it breaks it is broken about
//               as hard whatever the depth (0.6 of all the way next to the middle, all the way at the ends),
//               coming and going within 3 ms.
//               Bent, and bent roughly: a wave of the loop first loses what is near its middle (up to a quarter
//               of how loud the loop is just now: its loudest frame, going down by half in 8 ms), is then
//               driven up to sixteen times as hard into a ceiling that follows the loop itself (how loud it is
//               just now, less a quarter of that as soon as it is driven at all, and less three eighths more
//               by the time the mask is all the way; below, the ceiling is nearer than above, by a quarter),
//               and is taken down by chance, anew every four frames, by up to a half. So each wave is bent
//               flat with a gap where it crossed, and fizzes; it is not louder for it but ducked as by what
//               came in: by 4 dB half way, by 9 dB or so all the way.
//               Crushed: a frame of the loop is held for up to sixteen frames, set on a grid of steps (a power of
//               two, at the most half of how loud the loop is just now), and taken down as the bent one is.
//               Not while the knob is held to add. All of this is worked out anew every four frames; only the
//               wave itself is bent frame by frame
//   depth       0 to 100, the pack's VARIANCE: at 50 what comes in breaks nothing; over it the loop is bent, more
//               of it the further (all of it at 100); under it the loop is crushed, more of it the further (all
//               of it at 0)
//   sense       (masked) 0 never; from there the edge comes down from full scale by 0.6 dB a step, to 60 dB under
//               it at 100. What is half as loud again as the edge breaks the loop harder, twice as loud all the way
//   dirt        0 to 100: the loop as heard is bent as the mask bends it (the gap, the ceiling, the fizz), all the
//               time, all of it and in every way of playing: not at 0, all the way at 100, by the square of the
//               knob between. Its ceiling comes down by less than the mask's (by three eighths as soon as it
//               is on, by a 16th more at 100): by what a meter shows the loop is 1 to 2 dB quieter from 25
//               on and about 5 dB at 100, which the ear, with all that is new in the sound, takes for no
//               louder than it was. Where a mask bends too, the two go together
//   smear       0 to 100: the loop as heard is smeared out into one wide sound behind itself. At a quarter of the
//               frames (11 kHz), both sides as one: through four short delays that give back what they get a
//               little later (10 to 36 ms), then round and round two halves, each a short delay of that kind whose
//               length moves slowly (34 and 41 ms, by 3 ms), a long delay (182 and 170 ms), a dulling, another
//               short one (69 and 90 ms) and a long one (154 and 131 ms), into the other half. Four places of
//               the long delays are heard left and four right. The more smear, the more goes round (0.35 to 0.9:
//               3 s to half a minute of dying away, were it left to) and the more of it is heard beside less of the loop: at 100 the loop
//               itself is not heard, only what it leaves. It goes on for ten seconds after the loop stops, the
//               last second and a half of that fading. Not at 0. This pack's own, no pedal's; its round is laid
//               out as the one in J. Dattorro's paper of 1997 (Effect Design, part 1)
// The last three are made of the block once the loop is read, in this order: mask, dirt, smear; and only for
// blocks of MOODY_FRAMES frames. With none of them set, nothing of this is done and the sound is what it was.
//
// The ways change into each other through the plain loop: the grains of the one go down, then those of the other
// come up (6 ms each).
//
// Every sum is held at full scale. Nothing is divided but by its own small loop (the unit links no division), and
// nothing is multiplied past 32 bits.

#ifndef MOODY_CORE_H
#define MOODY_CORE_H

typedef unsigned int u32;

enum { MOODY_SLOTS = 65536, MOODY_MASK = MOODY_SLOTS - 1, MOODY_SIDES = 2, MOODY_RING_BYTES = MOODY_SLOTS * MOODY_SIDES * 4 };
enum { MOODY_CLOCKS = 11, MOODY_SPEEDS = 8, MOODY_PERCENT = 100 };
enum { MOODY_OFF = 0, MOODY_LISTENS = 1, MOODY_PLAYS = 2 };
// One, for a gain; the loop's least slots; the blocks under which a press is a tap (a quarter of a second); a gain's
// move a frame (from none to all in 256 frames, 6 ms)
enum { MOODY_ONE = 32768, MOODY_LEAST = 16, MOODY_TAP_BLOCKS = 172, MOODY_RAMP = 128 };
enum { MOODY_GRAIN_LEAST = 2048, MOODY_AMOUNT_MOST = 50 };  // a grain's frames at the least (46 ms); the amount's steps a side
enum { MOODY_GRAIN_FIRST = 50, MOODY_AMOUNT_FIRST = MOODY_AMOUNT_MOST };
enum { MOODY_TAPE = 0, MOODY_STRETCH = 1, MOODY_BURST = 2, MOODY_MASKED = 3, MOODY_WAYS = 4 };
// The blocks the last three parts are made for; the depth at the start (bent, half way; an even number, so the
// pack's steps of two reach the middle).
enum { MOODY_FRAMES = 64, MOODY_DEPTH_FIRST = 76, MOODY_DEPTH_NONE = 50 };
// The smear's twelve delays in quarter frames: the four before the round, then each half's four (the first of each
// with room for its length to move: MOODY_SMEAR_MOVES over its length of MOODY_SMEAR_A1_LONG, _B1_LONG). They lie
// behind the ring in the working memory, 16 bits a slot. For how many blocks it goes on after the loop (10 s), the
// last of them fading; and how many slots are cleared in a block once it has stopped.
enum { MOODY_SMEAR_I1 = 113, MOODY_SMEAR_I2 = 173, MOODY_SMEAR_I3 = 269, MOODY_SMEAR_I4 = 397,
       MOODY_SMEAR_A1 = 409, MOODY_SMEAR_A2 = 2011, MOODY_SMEAR_A3 = 757, MOODY_SMEAR_A4 = 1699,
       MOODY_SMEAR_B1 = 499, MOODY_SMEAR_B2 = 1877, MOODY_SMEAR_B3 = 991, MOODY_SMEAR_B4 = 1447,
       MOODY_SMEAR_A1_LONG = 373, MOODY_SMEAR_B1_LONG = 457, MOODY_SMEAR_MOVES = 32,
       MOODY_SMEAR_SLOTS = MOODY_SMEAR_I1 + MOODY_SMEAR_I2 + MOODY_SMEAR_I3 + MOODY_SMEAR_I4 + MOODY_SMEAR_A1 + MOODY_SMEAR_A2 + MOODY_SMEAR_A3
                        + MOODY_SMEAR_A4 + MOODY_SMEAR_B1 + MOODY_SMEAR_B2 + MOODY_SMEAR_B3 + MOODY_SMEAR_B4,
       MOODY_SMEAR_BYTES = 32768, MOODY_BYTES = MOODY_RING_BYTES + MOODY_SMEAR_BYTES,
       MOODY_SMEAR_BLOCKS = 6891, MOODY_SMEAR_FADES = 1024, MOODY_SMEAR_CLEARS = 512, MOODY_SMEAR_RUN = MOODY_FRAMES / 4,
       MOODY_SMEAR_LEVEL = 35660, MOODY_SMEAR_LESS = 253 };
// In bursts: the pace and the sense at the start, a step's frames at the least, how many slots of the loop are
// looked at in a block and how many pieces at the most, how many pieces are looked at before the first that
// counts, how many frames a voice takes to come up (and begins before its place), what is too quiet to be a sound
// (84 dB under full), and for how many blocks the pattern stays stirred after what came in (0.15 s).
enum { MOODY_PACE_FIRST = 50, MOODY_SENSE_FIRST = 0, MOODY_STEP_LEAST = 512, MOODY_SCAN = 128, MOODY_SCAN_PIECES = 16 };
enum { MOODY_SCAN_BEFORE = 32, MOODY_VOICE_FRAMES = 128, MOODY_VOICE_RAMP = MOODY_ONE / MOODY_VOICE_FRAMES };
enum { MOODY_QUIET = 1 << 16, MOODY_WILD_BLOCKS = 100 };
enum { MOODY_CLOCK_FIRST = 8, MOODY_LENGTH_FIRST = 100, MOODY_SPEED_FIRST = 5, MOODY_MIX_FIRST = 50 };

// The clock's steps in Hz, as the pedal names them.
static const u32 MOODY_CLOCK_HZ[MOODY_CLOCKS] = { 2000, 3000, 4000, 6000, 8000, 12000, 16000, 24000, 32000, 48000, 64000 };
// Slots a frame at each step, times 65536: clock x 65536 / 64000 slots a second, at 44,100 frames a second. All the
// ring's slots take 32, 21.3, 16, 10.7, 8, 5.3, 4, 2.7, 2, 1.3 and 1 second.
static const u32 MOODY_RATE[MOODY_CLOCKS] = { 3043, 4565, 6087, 9130, 12174, 18261, 24348, 36522, 48696, 73044, 97392 };
// How much of the sound a frame moves toward what comes in before a slot is written, and toward the loop after it
// is read, in 32768ths: a low pass of one pole at half the clock. Open from 32,000 Hz on.
static const u32 MOODY_SMOOTH[MOODY_CLOCKS] = { 4351, 6305, 8125, 11397, 14235, 18830, 22286, 26840, 32768, 32768, 32768 };
// Over how many slots the loop comes up at its start and goes down at its end, as a power of two: 2 to 3 ms.
static const unsigned char MOODY_FADE[MOODY_CLOCKS] = { 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7 };
// The speeds, in 4096ths: less than 0 is backward.
// In time with the unit's tempo (the knobs' `period` is the base's: a 96th of a beat in frames, times 2^18; 0 for
// free). A bar is four beats. The loop as played is then one of these lengths, in 96ths of a bar (a 32nd of a bar,
// a 24th, a 16th, a 12th, an 8th, a 6th, a quarter, a third, a half, two thirds, three quarters, 1, 2, 4 and 8
// bars), of those that fit into what was heard; a burst's step and the time from one grain to the next are one of
// the notes (a 32nd of a bar to a half).
enum { MOODY_DIVISIONS = 15, MOODY_DIVISION_FIRST = 11, MOODY_NOTES = 8, MOODY_STEP_NOTE_FIRST = 3, MOODY_GRAIN_NOTE_FIRST = 4,
       MOODY_PERIOD_LEAST = 1 << 22, MOODY_PERIOD_MOST = 1 << 30 };
static const unsigned short MOODY_DIVISION[MOODY_DIVISIONS] = { 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 72, 96, 192, 384, 768 };
static const unsigned char MOODY_NOTE[MOODY_NOTES] = { 3, 4, 6, 8, 12, 16, 24, 48 };

static const int MOODY_SPEED[MOODY_SPEEDS] = { -16384, -8192, -4096, -2048, 2048, 4096, 8192, 16384 };
// The stretch's head's share of the clock's speed at each step of the amount, in 32768ths: (step / 50) to the power
// of 1.3. A third of the way is a fifth of the speed, 0.6 of it a half.
static const u32 MOODY_AMOUNT[MOODY_AMOUNT_MOST + 1] = {
    0, 203, 499, 845, 1229, 1642, 2082, 2543, 3026, 3526, 4044, 4577, 5125,
    5687, 6263, 6850, 7450, 8061, 8682, 9315, 9957, 10609, 11270, 11941, 12620, 13308,
    14004, 14708, 15420, 16140, 16867, 17602, 18344, 19092, 19848, 20610, 21379, 22154, 22935,
    23723, 24517, 25317, 26122, 26934, 27751, 28574, 29402, 30235, 31074, 31919, 32768
};
// A burst's step, longer by 25ths of a doubling: 16384 times 2 to the power of j / 25.
static const u32 MOODY_PACE[25] = {
    16384, 16845, 17318, 17805, 18306, 18820, 19349, 19893, 20453, 21028, 21619, 22227, 22851,
    23494, 24154, 24834, 25532, 26249, 26987, 27746, 28526, 29328, 30153, 31000, 31872
};
// The length within one halving, in 32768ths: 2 to the power of -j / 10.
static const u32 MOODY_PART[10] = { 32768, 30574, 28526, 26616, 24834, 23170, 21619, 20171, 18820, 17560 };

// What the owner set, handed over each block.
//   on       not 0: it listens and plays. 0: the sound goes through, nothing is written
//   clock    0 to 10
//   length   0 to 100
//   speed    0 to 7
//   mix      0 to 100
//   place    0 to 100: where the part that is played lies in the whole loop
//   apart    not 0: the block comes back as the loop's share alone (see the mix)
//   presses  how often the knob went down, since ever: a new number is a press
//   down     not 0 while the knob is held down
//   way      MOODY_TAPE, MOODY_STRETCH, MOODY_BURST or MOODY_MASKED; stretched and in bursts the tape's speed is 1
//   grain    0 to 100: how long a grain lasts
//   amount   -50 to 50: how fast the stretch's head goes through the loop, and which way
//   pace     0 to 100: how long a burst's step lasts: an eighth of the loop's time at 50, a quarter of that at 100
//   sense    0 to 100: how little of what comes in stirs a burst's pattern, or breaks a masked loop; never at 0
//   depth    0 to 100: how a masked loop is broken: crushed under 50, bent over it, not at 50
//   dirt     0 to 100: how hard the loop as heard is bent, all the time
//   smear    0 to 100: how much the loop as heard is smeared out
struct MoodyKnobs { int on, clock, length, speed, mix; u32 presses, down; int way, grain, amount, pace, sense, place; u32 apart;
                   int depth, dirt, smear;
                   u32 period; int division, step_note, grain_note; };

enum { MOODY_OVERS = 8 };
static_assert(2 * MOODY_SMEAR_SLOTS + 8 * MOODY_FRAMES <= MOODY_SMEAR_BYTES, "the work behind the smear's delays");
// How many whole times the bursts look through a loop that does not change; and whether the blocks in which nothing
// changes over are made pass by pass. tests/moody_same.cpp sets both, to hold the two ways against each other.
#ifndef MOODY_SCAN_TIMES
#define MOODY_SCAN_TIMES 4u
#endif
#ifndef MOODY_QUICK
#define MOODY_QUICK 1
#endif
struct Moody {
    u32 state;                  // MOODY_OFF, MOODY_LISTENS or MOODY_PLAYS
    u32 write_at, write_part;   // listening: the ring's slot written last, and how far the head is past it (16 bits)
    u32 filled;                 // the ring's slots that hold what was heard since it was switched on, up to all
    u32 start, span;            // the loop: its first slot in the ring, and its slots
    int at;                     // the play head: its slot in the loop
    u32 part;                   // and how far it is past it (16 bits)
    u32 length;                 // the loop's slots as played: the span, shortened
    int speed;                  // the head's speed now, in 4096ths, on its way to the one set
    u32 way, leaving;           // the way the grains are in; and that they are going down for another
    int amount;                 // the stretch's head's share of the clock's speed now (32768ths, less than 0: backward)
    int stretch_at;             // the stretch's head: its slot in the loop
    u32 stretch_part;           // and how far it is past it (16 bits)
    u32 grain_gain;             // how much of what is heard of the loop is the grains (32768ths)
    u32 grain_phase;            // where the first grain is in its life, all of 32 bits; the second is half a life on
    u32 seed;                   // for the chance in where a grain begins
    int grain_at[2];            // each grain's place: its slot in the loop
    u32 grain_part[2];          // and how far it is past it (16 bits)
    // In bursts. The two grains are two voices that take turns: how much of each is heard and is to be, and how
    // fast each reads (slots a frame, times 65536); which one plays; the step, its frames left (and the part of a
    // frame the steps so far were cut short by, in 256ths), and the frames left of the sound it plays. The loop's
    // sounds: where each begins (slots from the start of the part that is played), how many there are, and the
    // loop's loudest frame. For how many blocks more the pattern is stirred, and that a step still is to be.
    // For who shows it, nothing of the sound: which sound the step that plays is, whether it was stirred (0: no;
    // else 1 an octave down, 2 a fifth up, 3 an octave up, 4 as it is), and how many steps began so far.
    u32 voice[2], voice_goal[2], voice_rate[2];
    u32 burst_voice, burst_step, burst_left, burst_part, burst_sound;
    u32 burst_now, burst_wild, burst_beats;
    u32 burst_at[8], burst_count, burst_peak;
    u32 wild_hold, wild_owed;
    // And the looking itself: the piece it is at, the level held from the pieces before and the one held a piece
    // earlier; that a rise is going on, where it began and its strongest piece so far; the sounds found so far,
    // where the last one was, and the loudest frame so far. The first pieces looked at only set the level held
    // and count for nothing; the first time through goes twice as fast.
    u32 scan_piece, scan_held, scan_before, scan_run, scan_from, scan_most, scan_rise[8], scan_at[8], scan_count, scan_last, scan_peak;
    u32 scan_skip, scan_first;
    // And of the piece it is in: the slots done, the loudest of them, that none was louder than what was held, and
    // how many came before the first that was.
    u32 scan_done, scan_loudest, scan_none, scan_ahead;
    u32 presses, dub, held;     // the presses seen; adding to the loop; for how many blocks the knob has been down
    u32 play_gain, dub_gain;    // how much of the loop is heard, and of the sound is added, in 32768ths
    u32 cut;                    // how much the sound is taken down by, in 32768ths: on its way to the mix's share
    u32 offset;                 // where the part that is played begins, in slots from the loop's start
    // In time: the length asked for (slots times 32768; 0 for free), what is left of a slot from the times through
    // so far, and the slots of this time through: one more now and then, so that on the whole the loop is as long
    // as asked to a part of a slot and does not fall behind the beat. That the head came round in the last block.
    // And for who shows it: the length that plays and the longest that fits (places in MOODY_DIVISION; -1: free).
    u32 sync_exact, sync_rest, sync_length, wrapped;
    int division_now, division_most;
    int in_left, in_right;      // the sound as written, smoothed
    int out_left, out_right;    // the loop as heard, smoothed
    u32 blocks;
    u32 mask_env;               // how hard the mask breaks the loop now (32768ths)
    u32 mask_peak;              // masked: how loud the loop is just now
    u32 mask_level;             // how loud it is of late
    u32 mask_most;              // and the loudest it was
    u32 mask_seed;              // the fizz's chance
    u32 mask_gate;              // how far the loop is over the mask's edge and may break (32768ths)
    u32 mask_hold;              // crushed: for how many frames more the held frame stays
    int mask_held[2];           // and that frame, each side
    // The smear: for how many blocks more it goes on, that it ran in the last block, how many of its slots are
    // known to be clear, where each of the twelve delays is, how far the two that move have turned, the two dulled
    // sounds, each side's last frame of it, and the sound that goes in, dulled.
    u32 smear_live, smear_ran, smear_clean, smear_at[12], smear_turn[2];
    int smear_damp[2], smear_was[2], smear_low;
    // Divisions remembered: what was divided last in each place, by what, and what it gave.
    u32 over_n[MOODY_OVERS], over_d[MOODY_OVERS], over_q[MOODY_OVERS];
    // The looking through the loop rests once it has been MOODY_SCAN_TIMES whole times through a loop that has not
    // changed: for which loop that was (its first slot, its pieces' size and its clock), and how many whole times.
    u32 scan_from_was, scan_size_was, scan_rate_was, scan_same;
};

// a + b, held at full scale.
static inline int moody_add(int a, int b) {
#if defined(__bfin__)
    // The unit's processor has this sum as one instruction; the compiler does not find it in the lines below,
    // which take it seven and a jump, some ten times a frame.
    int sum;
    asm("%0 = %1 + %2 (S);" : "=d"(sum) : "d"(a), "d"(b));
    return sum;
#endif
    u32 s = (u32)a + (u32)b;
    if ((int)(~((u32)a ^ (u32)b) & ((u32)a ^ s)) < 0) return a < 0 ? (int)0x80000000u : 0x7fffffff;
    return (int)s;
}

// x / 2 ^ bits, toward 0, as a division gives it: written out, since the compiler makes a test of the sign of a
// division, which on the unit costs more than these four steps.
static inline int moody_part(int x, u32 bits) { return (x + (int)((u32)(x >> 31) >> (32u - bits))) >> bits; }

// x times g / 32768, g from 0 to 32768, with one multiplication: to 20 bits of x and 12 of g, toward 0; and x
// itself, to the bit, where g is all. The looper's sums are made with it: the unit has few cycles to spare.
static inline int moody_times(int x, u32 g) {
    int p = moody_part(x, 12) * (int)(g >> 3);
    return g >= (u32)MOODY_ONE ? x : p;
}

// From a (t = 0) to b (t = 32768): with one multiplication, to 12 bits of t.
static inline int moody_between(int a, int b, u32 t) {
    int half = a >> 1;
    return (half + moody_part((b >> 1) - half, 12) * (int)(t >> 3)) * 2;
}

// n / d for a d that is not 0 and under 2^31, by shifting and subtracting.
static inline u32 moody_over(u32 n, u32 d) {
    u32 q = 0, r = 0;
    for (int b = 31; b >= 0; --b) {
        r = (r << 1) | ((n >> b) & 1u);
        if (r >= d) { r -= d; q |= 1u << b; }
    }
    return q;
}

// The same, remembered: most of what a block divides is what the block before divided.
static inline u32 moody_over_kept(Moody* m, u32 which, u32 n, u32 d) {
    if (m->over_d[which] != d || m->over_n[which] != n) {
        m->over_n[which] = n;
        m->over_d[which] = d;
        m->over_q[which] = moody_over(n, d);
    }
    return m->over_q[which];
}

static inline int moody_held(int v, int least, int most) { return v < least ? least : v > most ? most : v; }

// The larger of two.
static inline int moody_larger(int a, int b) { return a > b ? a : b; }
static inline u32 moody_size(int v) { u32 s = (u32)(v >> 31); return ((u32)v ^ s) - s; }

// The loop's slots at a length of 0 to 100: all of `span` at 100, below that by the knob's square, and a 1024th
// of it at the least.
static inline u32 moody_length(u32 span, int length) {
    u32 l = (u32)moody_held(length, 0, MOODY_PERCENT);
    if (l == (u32)MOODY_PERCENT) return span;
    u32 slots = (span * ((l * l * 53687u) >> 14)) >> 15, least = span >> 10;   // span up to 2^16, the square up to 2^15
    if (slots < least) slots = least;
    return slots < (u32)MOODY_LEAST ? (u32)MOODY_LEAST : slots > span ? span : slots;
}

// A grain's life in frames at a grain of 0 to 100, for a loop of which a quarter lasts `most` frames: the least at
// 0, `most` at 100 (where that is more), and between them by even steps of size. How many tenths of a halving lie
// between the two is counted in whole halvings, and the rest of one by a straight line.
static inline u32 moody_grain(u32 most, int grain) {
    u32 least = MOODY_GRAIN_LEAST;
    if (most <= least) return least;
    u32 tenths = 0, top = most;
    while (top >= 2u * least) { top >>= 1; tenths += 10u; }
    tenths += ((top - least) * 10u) >> 11;                // least is 2 to the 11th
    u32 down = (tenths * (u32)(MOODY_PERCENT - moody_held(grain, 0, MOODY_PERCENT)) * 41u) >> 12, halves = 0;   // a 100th of it
    while (down >= 10u) { down -= 10u; ++halves; }
    u32 frames = (((most >> halves) >> 4) * MOODY_PART[down]) >> 11;
    return frames < least ? least : frames;
}

// The amount of -50 to 50 as a share of the clock's speed, in 32768ths.
static inline int moody_amount(int amount) {
    int a = moody_held(amount, -MOODY_AMOUNT_MOST, MOODY_AMOUNT_MOST);
    return a < 0 ? -(int)MOODY_AMOUNT[-a] : (int)MOODY_AMOUNT[a];
}

// A frame of a loop that is bent: what is within `dead` of nothing is lost, the rest is driven `drive` / 1024 times
// as hard (to its 16 bits) into the ceilings `low` and `top`, which are 64ths of what comes back.
static inline int moody_bent(int y, int dead, int drive, int low, int top) {
    y = y > dead ? y - dead : y < -dead ? y + dead : 0;
    int p = (y >> 16) * drive;
    return (p >= top ? top : p <= low ? low : p) * 64;
}

static inline int moody_short(int v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }

// The smear's delays are worked a block at a time: MOODY_SMEAR_RUN quarter frames through one delay, then through the
// next. None is shorter than that, so what is read in a block was written before it, and nothing changes by it but
// the time it takes (each of these is a short loop that the unit's few registers hold).
//
// A short delay that gives back what it gets (`gives` of it, 32768ths): `size` slots at `line`, `*at` the one it
// is at; `x` goes in and comes back.
static inline void moody_gives_run(short* line, u32* at, u32 size, int* x, int gives) {
    u32 i = *at;
    for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
        int in = x[n], y = (int)line[i] - ((in * gives) >> 15);
        line[i] = (short)moody_short(in + ((y * gives) >> 15));
        x[n] = y;
        if (++i == size) i = 0;
    }
    *at = i;
}

// The same with a length that moves: `back` slots and 256ths of one, and on top of that a triangle of 0 to
// MOODY_SMEAR_MOVES slots that `*turn` goes through, further by `pace` every quarter frame, begun half way where
// `flip` is 0x8000.
static inline void moody_gives_moved_run(short* line, u32* at, u32 size, u32 back, u32* turn, u32 pace, u32 flip, int* x, int gives) {
    u32 i = *at, angle = *turn;
    for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
        angle += pace;
        u32 tri = (angle >> 16) ^ flip;
        tri = tri < 32768u ? tri : 65535u - tri;
        u32 far = back + (tri >> 2), whole = far >> 8;
        u32 first = i >= whole ? i - whole : i + size - whole, second = first == 0u ? size - 1u : first - 1u;
        int z = (int)line[first] + ((((int)line[second] - (int)line[first]) * (int)(far & 255u)) >> 8);
        int in = x[n], y = z - ((in * gives) >> 15);
        line[i] = (short)moody_short(in + ((y * gives) >> 15));
        x[n] = y;
        if (++i == size) i = 0;
    }
    *at = i;
    *turn = angle;
}

// A long delay: what it holds at `at` and after comes out to `out`, and is not taken out of it.
static inline void moody_read_run(const short* line, u32 at, u32 size, int* out) {
    for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
        out[n] = (int)line[at];
        if (++at == size) at = 0;
    }
}

// A long delay: `x` goes in at `*at` and after.
static inline void moody_write_run(short* line, u32* at, u32 size, const int* x) {
    u32 i = *at;
    for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
        line[i] = (short)moody_short(x[n]);
        if (++i == size) i = 0;
    }
    *at = i;
}

// A long delay: `x` goes in and what it held there comes back in `x`.
static inline void moody_swap_run(short* line, u32* at, u32 size, int* x) {
    u32 i = *at;
    for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
        int out = (int)line[i];
        line[i] = (short)moody_short(x[n]);
        x[n] = out;
        if (++i == size) i = 0;
    }
    *at = i;
}

// What went into a delay `back` slots before each quarter frame of the block just worked (`at` is where the delay
// is now, `back` + MOODY_SMEAR_RUN at the most `size`): added to `out`, or taken from it.
static inline void moody_tap_run(const short* line, u32 at, u32 size, u32 back, int* out, int taken) {
    u32 far = back + (u32)MOODY_SMEAR_RUN - 1u, i = at >= far ? at - far : at + size - far;
    for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
        out[n] += taken ? -(int)line[i] : (int)line[i];
        if (++i == size) i = 0;
    }
}

// ---- The passes of a block in which nothing changes over: the same sums as the frame by frame loop of moody_block,
// to the bit, each in a loop of its own that the unit's few registers hold.

// A one pole low pass over a block, in place; and the same where only where it ends is wanted.
static inline int moody_low_run(int* y, u32 smooth, int now) {
    int keep = (int)(((u32)MOODY_ONE - smooth) >> 3), take = (int)(smooth >> 3);
    for (u32 i = 0; i < (u32)MOODY_FRAMES; ++i) {
        now = moody_add(moody_part(now, 12) * keep, moody_part(y[i], 12) * take);
        y[i] = now;
    }
    return now;
}
static inline int moody_low_end(const int* y, u32 smooth, int now) {
    if (smooth == (u32)MOODY_ONE) return y[MOODY_FRAMES - 1];
    int keep = (int)(((u32)MOODY_ONE - smooth) >> 3), take = (int)(smooth >> 3);
    for (u32 i = 0; i < (u32)MOODY_FRAMES; ++i) now = moody_add(moody_part(now, 12) * keep, moody_part(y[i], 12) * take);
    return now;
}

// One side of the loop read from `slots` on, `rel` (16 bits of a slot) past it, `step` further every frame.
static inline void moody_read_line(const int* slots, int rel, int step, int* out, u32 n) {
    for (; n != 0; --n) {
        const int* p = slots + (rel >> 16);
        int half = p[0] >> 1, on = (p[1] >> 1) - half;
        *out++ = (half + moody_part(on, 12) * (int)(((u32)rel & 0xffffu) >> 4)) * 2;
        rel += step;
    }
}
// The same, each frame times its share, put into `out` or added to it.
static inline void moody_read_share(const int* slots, u32 rel, u32 step, const u32* share, int* out, u32 n, u32 more) {
    if (more) {
        for (; n != 0; --n) {
            const int* p = slots + (rel >> 16);
            int half = p[0] >> 1, on = (p[1] >> 1) - half;
            int y = (half + moody_part(on, 12) * (int)((rel & 0xffffu) >> 4)) * 2;
            *out = moody_add(*out, moody_times(y, *share++));
            ++out;
            rel += step;
        }
    } else {
        for (; n != 0; --n) {
            const int* p = slots + (rel >> 16);
            int half = p[0] >> 1, on = (p[1] >> 1) - half;
            int y = (half + moody_part(on, 12) * (int)((rel & 0xffffu) >> 4)) * 2;
            *out++ = moody_times(y, *share++);
            rel += step;
        }
    }
}

// A place in the loop, `far` (16 bits of a slot) further, round the loop's ends. Answers whether it came round.
static inline u32 moody_go(int* at, u32* part, int far, int length) {
    int f = (int)*part + far, a = *at + (f >> 16);
    u32 round = 0;
    while (a >= length) { a -= length; round = 1; }
    while (a < 0) { a += length; round = 1; }
    *at = a;
    *part = (u32)f & 0xffffu;
    return round;
}

// `n` frames of one grain, from its place on; its place moves.
static inline void moody_grain_run(const int* ring, u32 start, u32 length, u32 fade, int* at, u32* part, u32 step, u32* share, int* left, int* right, u32 n, u32 more) {
    u32 place = ((u32)*at << 16) | *part, last = place + step * (n - 1u), limit = length << 16, full = (u32)MOODY_ONE << (fade + 1u);
    u32 slot = (start + (u32)*at) & (u32)MOODY_MASK;
    // Away from the loop's ends and the ring's: nothing to look at frame by frame.
    if (place >= full && last >= place && limit - last >= full && limit - last <= limit - place && slot + (step * n >> 16) + 2u < (u32)MOODY_SLOTS) {
        moody_read_share(ring + slot, *part, step, share, left, n, more);
        moody_read_share(ring + MOODY_SLOTS + slot, *part, step, share, right, n, more);
        moody_go(at, part, (int)(step * n), (int)length);
        return;
    }
    int a = *at;
    u32 p = *part;
    const int* ring_right = ring + MOODY_SLOTS;
    for (u32 i = 0; i < n; ++i) {
        u32 here = ((u32)a << 16) | p, left_over = limit - here;
        u32 edge = (here < left_over ? here : left_over) >> (fade + 1u);
        if (edge > (u32)MOODY_ONE) edge = MOODY_ONE;
        u32 heard = (share[i] * edge) >> 15, t = p >> 1;
        u32 s = (start + (u32)a) & (u32)MOODY_MASK, next = (s + 1u) & (u32)MOODY_MASK;
        int l = moody_times(moody_between(ring[s], ring[next], t), heard), r = moody_times(moody_between(ring_right[s], ring_right[next], t), heard);
        left[i] = more ? moody_add(left[i], l) : l;
        right[i] = more ? moody_add(right[i], r) : r;
        p += step;
        a += (int)(p >> 16);
        p &= 0xffffu;
        if (a >= (int)length) a -= (int)length;
    }
    *at = a;
    *part = p;
}

// One block: `frames` frames of both sides, changed in place. `ring` is the working memory, MOODY_BYTES of it, all 0
// at first: the left side's slots, then the right side's, then the smear's delays.
#if defined(__bfin__)
__attribute__((always_inline))   // so that the pack's `apart` is known in it, and the arrays that needs not are left out
#endif
static inline void moody_block(Moody* m, int* ring, const MoodyKnobs* k, int* left, int* right, u32 frames) {
    u32 clock = (u32)moody_held(k->clock, 0, MOODY_CLOCKS - 1);
    u32 rate = MOODY_RATE[clock], smooth = MOODY_SMOOTH[clock];
    ++m->blocks;

    // Switched on and off.
    if (!k->on) {
        m->state = MOODY_OFF;
        m->dub = 0;
        if (m->play_gain == 0 && m->cut == 0) {           // nothing to let die away: the sound is not touched
            m->mask_env = m->mask_hold = m->smear_live = m->smear_ran = 0;
            if (k->apart) for (u32 i = 0; i < frames; ++i) left[i] = right[i] = 0;
            return;
        }
    } else if (m->state == (u32)MOODY_OFF) {
        m->state = MOODY_LISTENS;
        m->filled = 0;
        m->write_part = 0;
        m->presses = k->presses;                          // a press made while it was off is none
        m->dub = 0;
    }

    // The knob.
    if (m->state != (u32)MOODY_OFF && k->presses != m->presses) {
        m->presses = k->presses;
        if (m->state == (u32)MOODY_LISTENS) {              // the loop: what was heard last, from its oldest slot
            m->span = m->filled < (u32)MOODY_LEAST ? (u32)MOODY_LEAST : m->filled;
            m->start = (m->write_at + 1u - m->span) & (u32)MOODY_MASK;
            m->at = 0;
            m->part = 0;
            if (m->play_gain == 0) m->out_left = m->out_right = 0;
            m->state = MOODY_PLAYS;
            m->dub = 0;
            m->way = MOODY_TAPE;                           // a new loop: the way set begins anew, with the tape's head
            m->leaving = 0;
            m->grain_gain = 0;
        } else {                                          // while it plays: added to, from this moment
            m->dub = 1;
            m->held = 0;
        }
    }
    if (m->dub) {
        if (k->down) {
            if (m->held < (u32)MOODY_TAP_BLOCKS) ++m->held;
        } else {
            m->dub = 0;
            if (m->held < (u32)MOODY_TAP_BLOCKS) {         // a tap: it listens again, writing on from the loop's end
                m->state = MOODY_LISTENS;
                m->write_at = (m->start + m->span - 1u) & (u32)MOODY_MASK;
                m->write_part = 0;
                m->filled = m->span;
            }
        }
    }

    // The way of playing. Out of stretched, the tape's head is put where the stretch's stood. A new way begins once
    // nothing of the grains of the one before is heard: stretched, with its head where the tape's is, at the amount
    // set; in bursts, with the loop from its start as the one sound until the loop has been looked through.
    u32 want = (u32)moody_held(k->way, 0, MOODY_WAYS - 1);
    int amount_goal = moody_amount(k->amount);
    if (want != m->way) {
        if (m->way == (u32)MOODY_STRETCH && !m->leaving) {
            m->at = m->stretch_at;
            m->part = m->stretch_part;
        }
        m->leaving = 1;
        if (m->way == (u32)MOODY_TAPE || m->way == (u32)MOODY_MASKED || m->grain_gain == 0 || m->play_gain == 0) {
            m->way = want;
            m->leaving = 0;
            m->grain_gain = 0;
            if (want == (u32)MOODY_STRETCH) {
                m->stretch_at = m->at;
                m->stretch_part = m->part;
                m->amount = amount_goal;
            } else if (want == (u32)MOODY_BURST) {
                m->burst_at[0] = 0;
                m->burst_count = 1;
                m->burst_peak = 0x40000000u;
                m->scan_piece = 256u - (u32)MOODY_SCAN_BEFORE;   // the loop's last pieces first: what its first is held against
                m->scan_skip = MOODY_SCAN_BEFORE;
                m->scan_first = 1;
                m->scan_held = m->scan_before = m->scan_run = m->scan_count = m->scan_peak = m->scan_last = 0;
                m->scan_done = m->scan_loudest = m->scan_ahead = 0;
                m->scan_none = 1;
                m->voice[0] = m->voice[1] = m->voice_goal[0] = m->voice_goal[1] = 0;
                m->voice_rate[0] = m->voice_rate[1] = rate;
                m->burst_step = 7;
                m->burst_left = m->burst_part = m->burst_sound = 0;
                m->burst_now = m->burst_wild = 0;
                m->wild_hold = m->wild_owed = 0;
            }
        }
    } else m->leaving = 0;
    u32 grains = m->leaving || m->way == (u32)MOODY_MASKED ? (u32)MOODY_TAPE : m->way;    // what is to be heard: masked, the tape
    u32 stretch = m->way == (u32)MOODY_STRETCH ? 1u : 0u, burst = m->way == (u32)MOODY_BURST ? 1u : 0u;
    if (stretch) {
        int amount_move = (amount_goal - m->amount) >> 2;
        if (amount_move == 0 || m->play_gain == 0) m->amount = amount_goal; else m->amount += amount_move;
    }
    int amount = m->amount;
    u32 amount_size = moody_size(amount);
    // The stretch's head: slots a frame, times 65536.
    int head_step = amount_size >= (u32)MOODY_ONE ? (int)rate : (int)(((rate >> 2) * amount_size) >> 13);
    if (amount < 0) head_step = -head_step;

    // The tape's head's speed, on its way to the one set (1 while stretched or in bursts); at once while nothing of the loop is
    // heard.
    int goal = grains != (u32)MOODY_TAPE ? 4096 : MOODY_SPEED[moody_held(k->speed, 0, MOODY_SPEEDS - 1)];
    int move = (goal - m->speed) >> 3;
    if (move == 0 || m->play_gain == 0) m->speed = goal; else m->speed += move;
    int step = ((int)rate * m->speed) >> 12;              // slots a frame, times 65536: under 2^31 before the shift
    u32 step_size = step < 0 ? (u32)(0 - step) : (u32)step;

    u32 grain_goal = grains != (u32)MOODY_TAPE ? (u32)MOODY_ONE : 0u;
    if (m->play_gain == 0) m->grain_gain = grain_goal;    // nothing of the loop is heard: at once

    // The loop as played. In time, it is the length chosen or the longest that fits, and the lengths lie at the end
    // of what was heard: the loop is made when its last bar is over, and that bar is the one to play.
    u32 all = m->span < (u32)MOODY_LEAST ? (u32)MOODY_LEAST : m->span;
    u32 length = moody_length(all, k->length), whole = all, exact = 0;
    u32 period = k->period >= (u32)MOODY_PERIOD_LEAST && k->period <= (u32)MOODY_PERIOD_MOST ? k->period : 0u;
    m->division_now = m->division_most = -1;
    if (period) {
        // A 96th of a bar in slots, times 65536: the period's 16 bits to the left of a frame, times the rate.
        u32 unit = (period >> 16) * rate + (((period & 0xffffu) * (rate >> 1)) >> 15);
        int least = -1, most = -1;
        for (int d = 0; d < (int)MOODY_DIVISIONS; ++d) {
            u32 slots = ((unit >> 12) * MOODY_DIVISION[d]) >> 4;
            if (slots > all + 2u) break;                  // what was heard may be the length to the slot: at 120 it is
            if (slots < 2u * (u32)MOODY_LEAST) continue;
            if (least < 0) least = d;
            most = d;
        }
        if (most >= 0) {
            int d = moody_held(k->division, least, most);
            exact = (unit >> 1) * MOODY_DIVISION[d];
            whole = (((unit >> 1) * MOODY_DIVISION[most]) >> 15) + 1u;
            if (whole > all) whole = all;
            if (exact > whole << 15) exact = whole << 15;
            if (exact != m->sync_exact) {
                m->sync_exact = exact;
                m->sync_rest = 0;
                m->sync_length = exact >> 15;
            } else if (m->wrapped) {
                u32 rest = m->sync_rest + (exact & 32767u);
                m->sync_length = (exact >> 15) + (rest >> 15);
                m->sync_rest = rest & 32767u;
            }
            length = m->sync_length;
            m->division_now = d;
            m->division_most = most;
        }
    }
    if (exact == 0) m->sync_exact = 0;
    m->wrapped = 0;
    m->length = length;
    while (m->at >= (int)length) m->at -= (int)length;    // the loop made shorter over the head
    // Where the part lies. Moved, the head stays on its slot of the ring while that is in the part.
    // In time it lies a whole number of its own lengths in.
    u32 room = whole - length;
    u32 offset = (room * (u32)moody_held(k->place, 0, MOODY_PERCENT) * 41u) >> 12;
    if (offset > room) offset = room;
    if (exact != 0 && offset != 0) {
        u32 parts = moody_over(offset, exact >> 15);
        while (parts != 0 && ((parts * exact) >> 15) > room) --parts;
        offset = (parts * exact) >> 15;
    }
    offset += all - whole;
    if (offset != m->offset) {
        int moved = (int)m->offset - (int)offset;
        m->at += moved;
        if (m->at < 0 || m->at >= (int)length) { m->at = 0; m->part = 0; }
        m->stretch_at += moved;
        if (m->stretch_at < 0 || m->stretch_at >= (int)length) { m->stretch_at = 0; m->stretch_part = 0; }
        m->offset = offset;
    }
    u32 from = (m->start + offset) & (u32)MOODY_MASK;      // the part's first slot in the ring
    u32 fade = MOODY_FADE[clock];
    while ((2u << fade) > length) --fade;                 // both ends' slopes fit into the loop
    u32 fade_slots = 1u << fade;
    while (m->stretch_at >= (int)length) m->stretch_at -= (int)length;
    // The grains: where the head is until they are heard (the first at its loudest, the second about to begin),
    // and back to the head where the loop was made shorter over one.
    for (u32 g = 0; g < 2u; ++g) {
        if (m->grain_gain == 0 || m->grain_at[g] >= (int)length || m->grain_at[g] < 0) {
            m->grain_at[g] = stretch ? m->stretch_at : m->at;
            m->grain_part[g] = stretch ? m->stretch_part : m->part;
        }
    }
    if (m->grain_gain == 0) m->grain_phase = 0x80000000u;
    // A grain's life in frames, and how far its life goes on a frame; how much more each of two grains is given
    // where they cross (none at an amount of all, all of it from a half down); and how far off the head a
    // grain may begin, in slots: an eighth of what it reads, times how slow the head is, squared.
    // In time, a grain begins every note chosen (a life is two of them), halved until a life is no more than half
    // the loop's time.
    u32 grain_most = moody_over_kept(m, 0u, (length >> 2) << 16, rate);
    u32 grain_frames = moody_grain(grain_most, k->grain);
    if (period && stretch) {
        u32 life = ((period >> 8) * MOODY_NOTE[moody_held(k->grain_note, 0, MOODY_NOTES - 1)]) >> 7;
        while (life > 2u * grain_most + (grain_most >> 6) && life >= 2u * (u32)MOODY_GRAIN_LEAST) life >>= 1;   // half of it to the frame is
        grain_frames = life < (u32)MOODY_GRAIN_LEAST ? (u32)MOODY_GRAIN_LEAST : life;
    }
    u32 phase_step = moody_over_kept(m, 1u, 0x80000000u, grain_frames) << 1;
    u32 off = moody_size((int)MOODY_ONE - amount);
    u32 bend = off >= 16384u ? (u32)MOODY_ONE : off << 1;
    u32 slow = (u32)MOODY_ONE - (amount_size > (u32)MOODY_ONE ? (u32)MOODY_ONE : amount_size);
    u32 stray = stretch ? ((((slow * slow) >> 15) * ((grain_frames * (rate >> 4)) >> 15)) >> 15) : 0u;
    if (stray >= length) stray = length - 1u;

    // In bursts: the loop is looked through a little further; a step's frames; and whether what comes in is loud
    // enough to stir the pattern.
    u32 step_frames = (u32)MOODY_STEP_LEAST << 8, count = m->burst_count;
    if (burst) {
        u32 piece_slots = length >> 8;
        if (m->dub || m->dub_gain != 0 || from != m->scan_from_was || piece_slots != m->scan_size_was || rate != m->scan_rate_was || m->scan_first) {
            m->scan_from_was = from;
            m->scan_size_was = piece_slots;
            m->scan_rate_was = rate;
            m->scan_same = 0;
        }
        if (piece_slots != 0 && m->state == (u32)MOODY_PLAYS && m->scan_same < (u32)MOODY_SCAN_TIMES) {
            // Rises less than a tenth of a second apart are one sound (4 pieces at the least, 32 at the most).
            u32 near = (u32)moody_held((int)moody_over_kept(m, 4u, 4410u * (rate >> 4), piece_slots << 12), 4, 32) * piece_slots;
            // With the dirt or the smear on, the looking goes at half its speed: the three together are the most
            // a block has to do.
            u32 slots_left = m->scan_first ? (u32)MOODY_SCAN << 1 : (u32)MOODY_SCAN;
            if (k->dirt != 0 || k->smear != 0) slots_left >>= 1;
            for (u32 pieces = 0; pieces < (u32)MOODY_SCAN_PIECES && slots_left != 0; ++pieces) {
                u32 piece = m->scan_piece, done = m->scan_done, first = from + piece * piece_slots + done;
                u32 n = done < piece_slots ? piece_slots - done : 0u;
                if (n > slots_left) n = slots_left;
                u32 held = m->scan_held, before = m->scan_before, edge = before + (before >> 2), none = m->scan_none, ahead = m->scan_ahead;
                int loudest = (int)m->scan_loudest;
                for (u32 s = 0; s < n; ++s) {
                    u32 slot = (first + s) & (u32)MOODY_MASK;
                    u32 v = (moody_size(ring[slot]) >> 2) + (moody_size(ring[MOODY_SLOTS + slot]) >> 2);
                    loudest = moody_larger(loudest, (int)v);
                    none &= v > edge ? 0u : 1u;           // counted on until the first frame louder than what was held
                    ahead += none;
                }
                slots_left -= n;
                done += n;
                if (done < piece_slots) {                 // the piece goes on in the next block
                    m->scan_done = done;
                    m->scan_loudest = (u32)loudest;
                    m->scan_none = none;
                    m->scan_ahead = ahead;
                    break;
                }
                m->scan_done = m->scan_loudest = m->scan_ahead = 0;
                m->scan_none = 1;
                u32 level = (u32)loudest, rise = level > before ? level - before : 0u;
                u32 skipped = m->scan_skip, rising = none ^ 1u;
                if (level > m->scan_peak) m->scan_peak = level;
                if (skipped) m->scan_skip = skipped - 1u;
                else {
                    if (rising) {                         // a rise begins at its first louder frame, and is as strong as its strongest piece
                        if (!m->scan_run) {
                            m->scan_run = 1;
                            m->scan_from = piece * piece_slots + ahead;
                            m->scan_most = 0;
                        }
                        if (rise > m->scan_most) m->scan_most = rise;
                    }
                    if (m->scan_run && (!rising || piece == 255u)) {   // a rise is over: a sound of the loop
                        u32 found = m->scan_count, most = m->scan_most, place = m->scan_from;
                        m->scan_run = 0;
                        if (most >= (u32)MOODY_QUIET) {
                            if (found != 0 && place - m->scan_last < near) {   // one with the sound before it; its
                                if (most > m->scan_rise[found - 1u]) {        // place where that was next to nothing
                                    if ((most >> 2) > m->scan_rise[found - 1u]) m->scan_at[found - 1u] = place;
                                    m->scan_rise[found - 1u] = most;
                                }
                            } else if (found < 8u) {
                                m->scan_at[found] = place;
                                m->scan_rise[found] = most;
                                m->scan_count = found + 1u;
                            } else {                      // a ninth: the weakest of them goes
                                u32 weakest = 0;
                                for (u32 s = 1; s < 8u; ++s) if (m->scan_rise[s] < m->scan_rise[weakest]) weakest = s;
                                if (most > m->scan_rise[weakest]) {
                                    for (u32 s = weakest; s < 7u; ++s) {
                                        m->scan_at[s] = m->scan_at[s + 1u];
                                        m->scan_rise[s] = m->scan_rise[s + 1u];
                                    }
                                    m->scan_at[7] = place;
                                    m->scan_rise[7] = most;
                                }
                            }
                            m->scan_last = place;
                        }
                    }
                }
                m->scan_before = held;
                held -= held >> 3;
                m->scan_held = level > held ? level : held;
                if (++piece == 256u) piece = 0;
                if (piece == 0 && !skipped) {             // all of the loop: what was found is the pattern now
                    u32 most = 0, kept = 0;
                    for (u32 s = 0; s < m->scan_count; ++s) if (m->scan_rise[s] > most) most = m->scan_rise[s];
                    for (u32 s = 0; s < m->scan_count; ++s) if (m->scan_rise[s] >= (most >> 3)) m->burst_at[kept++] = m->scan_at[s];
                    if (kept == 0) { m->burst_at[0] = 0; kept = 1; }   // nothing rises: the loop is the one sound
                    m->burst_count = count = kept;
                    m->burst_peak = m->scan_peak;
                    m->scan_peak = m->scan_count = 0;
                    m->scan_first = 0;
                    ++m->scan_same;
                }
                m->scan_piece = piece;
            }
        }
        // A step: an eighth of the loop's time at a pace of 50, by even steps of size down to a quarter of that at
        // 100 and up to four times it at 0 (the loop's frames to a 256th of one).
        // In time, a step is the note chosen: the further up, the shorter.
        if (period) step_frames = (period >> 8) * MOODY_NOTE[MOODY_NOTES - 1 - moody_held(k->step_note, 0, MOODY_NOTES - 1)];
        else {
            u32 halves = moody_over_kept(m, 5u, length << 15, rate), rest = (length << 15) - halves * rate;
            u32 loop_frames = (halves << 9) + moody_over_kept(m, 6u, rest << 9, rate);
            u32 slower = (u32)(MOODY_PERCENT - moody_held(k->pace, 0, MOODY_PERCENT)), doubles = 0;
            while (slower >= 25u) { slower -= 25u; ++doubles; }
            u32 quarter = loop_frames >> 5;
            step_frames = (((quarter >> 14) * MOODY_PACE[slower]) + (((quarter & 16383u) * MOODY_PACE[slower]) >> 14)) << doubles;
        }
        if (step_frames < (u32)MOODY_STEP_LEAST << 8) step_frames = (u32)MOODY_STEP_LEAST << 8;
        // What comes in stirs the pattern where its loudest frame is over the sense's edge: about the loop's own
        // loudest at 40, 6 dB less every 7.5 from there, and never at 0. Nor while the loop is added to: what is
        // added is then heard against the pattern as it is.
        u32 sense = (u32)moody_held(k->sense, 0, MOODY_PERCENT), stirred = 0;
        if (m->dub) m->wild_hold = m->wild_owed = 0;
        else if (sense != 0 && m->state == (u32)MOODY_PLAYS) {
            u32 tenths = (sense * 43u) >> 5, halvings = 0;
            while (tenths >= 10u) { tenths -= 10u; ++halvings; }
            u32 edge = (m->burst_peak >> 15) * MOODY_PART[tenths];
            if (halvings >= 5u) edge >>= halvings - 5u;
            else edge = edge > (0x7fffffffu >> (5u - halvings)) ? 0x7fffffffu : edge << (5u - halvings);
            if (edge < (u32)MOODY_QUIET) edge = MOODY_QUIET;
            int loudest = 0;
            for (u32 i = 0; i < frames; ++i) loudest = moody_larger(loudest, (int)((moody_size(left[i]) >> 2) + (moody_size(right[i]) >> 2)));
            stirred = (u32)loudest > edge ? 1u : 0u;
        }
        if (stirred) {
            m->wild_hold = MOODY_WILD_BLOCKS;
            m->wild_owed = 1;
        } else if (m->wild_hold != 0) --m->wild_hold;
    }
    if (count == 0) count = 1;

    // The mask: how hard it is to break the loop at the end of this block. What it was dies away (a tenth of a
    // second); what comes in over the sense's edge sets it anew.
    u32 dirt = (u32)moody_held(k->dirt, 0, MOODY_PERCENT), smear = (u32)moody_held(k->smear, 0, MOODY_PERCENT);
    u32 mask_goal = m->mask_env - (m->mask_env >> 6);
    mask_goal = mask_goal > 8u ? mask_goal - 8u : 0u;
    if (m->way == (u32)MOODY_MASKED && !m->leaving && !m->dub && m->state == (u32)MOODY_PLAYS) {
        u32 sense = (u32)moody_held(k->sense, 0, MOODY_PERCENT), halvings = 0;
        if (sense != 0) {
            while (sense >= 10u) { sense -= 10u; ++halvings; }
            u32 edge = (32768u * MOODY_PART[sense]) >> halvings;
            int loudest = 0;
            for (u32 i = 0; i < frames; ++i) loudest = moody_larger(loudest, (int)((moody_size(left[i]) >> 2) + (moody_size(right[i]) >> 2)));
            u32 hit = (u32)loudest > edge << 1 ? (u32)MOODY_ONE : (u32)loudest > edge + (edge >> 1) ? 24576u : (u32)loudest > edge ? 16384u : 0u;
            if (hit > mask_goal) mask_goal = hit;
        }
    }
    // The smear goes on for as long as the loop is heard, and for a while after. Its delays are cleared once it
    // has stopped, a few in a block; what is left of that when it begins again, at once.
    short* smear_line = (short*)(ring + MOODY_SLOTS * MOODY_SIDES);
    u32 smears = 0;
    if (smear != 0 && frames == (u32)MOODY_FRAMES) {
        if (m->state == (u32)MOODY_PLAYS || m->play_gain != 0) m->smear_live = MOODY_SMEAR_BLOCKS;
        else if (m->smear_live != 0) --m->smear_live;
        smears = m->smear_live != 0 ? 1u : 0u;
    } else m->smear_live = 0;
    if (smears) {
        if (!m->smear_ran) {
            for (u32 s = m->smear_clean; s < (u32)MOODY_SMEAR_SLOTS; ++s) smear_line[s] = 0;
            for (u32 s = 0; s < 12u; ++s) m->smear_at[s] = 0;
            m->smear_damp[0] = m->smear_damp[1] = m->smear_was[0] = m->smear_was[1] = m->smear_low = 0;
        }
        m->smear_clean = 0;
    } else if (m->smear_clean < (u32)MOODY_SMEAR_SLOTS) {
        u32 end = m->smear_clean + (u32)MOODY_SMEAR_CLEARS;
        if (end > (u32)MOODY_SMEAR_SLOTS) end = MOODY_SMEAR_SLOTS;
        for (u32 s = m->smear_clean; s < end; ++s) smear_line[s] = 0;
        m->smear_clean = end;
    }
    m->smear_ran = smears;
    // With any of the three, the frames below leave the loop as read in the block, and the sound's share beside it.
    // So too for a masked loop that may be broken, whose loudest frame is kept.
    u32 masks = m->way == (u32)MOODY_MASKED && k->sense > 0 && m->state == (u32)MOODY_PLAYS ? 1u : 0u;
    u32 colour = frames == (u32)MOODY_FRAMES && (masks | mask_goal | m->mask_env | dirt | smears) != 0 ? 1u : 0u;
    if (!colour) m->mask_env = m->mask_hold = 0;
    if (!masks && mask_goal == 0 && dirt == 0) m->mask_peak = m->mask_level = m->mask_most = m->mask_gate = 0;
    int dry_left[MOODY_FRAMES], dry_right[MOODY_FRAMES];

    // How far into a frame a slot is passed: the way to it times 2^31 / the way of the whole frame, in 32768ths.
    u32 rate_over = moody_over_kept(m, 2u, 0x80000000u, rate);
    u32 step_over = step_size >= 16u ? moody_over_kept(m, 3u, 0x80000000u, step_size) : 0u;

    // The mix: the loop's share, and the sound's what is left of one, for as long as it is switched on.
    u32 mix = (u32)moody_held(k->mix, 0, MOODY_PERCENT);
    u32 wet = (mix * 20972u) >> 6;                        // 16384 at 50, 32768 at 100
    u32 cut = m->cut, cut_goal = k->on ? wet : 0u, apart = k->apart;

    int* ring_left = ring;
    int* ring_right = ring + MOODY_SLOTS;
    u32 state = m->state, start = from, dub = m->dub;
    u32 write_at = m->write_at, write_part = m->write_part, filled = m->filled;
    int at = m->at;
    u32 part = m->part, play_gain = m->play_gain, dub_gain = m->dub_gain;
    int in_left = m->in_left, in_right = m->in_right, out_left = m->out_left, out_right = m->out_right;
    u32 grain_gain = m->grain_gain, phase = m->grain_phase, seed = m->seed;
    int stretch_at = m->stretch_at;
    u32 stretch_part = m->stretch_part;
    u32 voice[2] = { m->voice[0], m->voice[1] }, voice_goal[2] = { m->voice_goal[0], m->voice_goal[1] };
    u32 grain_rate[2] = { burst ? m->voice_rate[0] : rate, burst ? m->voice_rate[1] : rate };   // slots a frame, times 65536
    u32 burst_voice = m->burst_voice, burst_step = m->burst_step, burst_left = m->burst_left, burst_part = m->burst_part;
    u32 burst_sound = m->burst_sound, wild_owed = m->wild_owed, wild_held = m->wild_hold != 0 ? 1u : 0u;
    int grain_at[2] = { m->grain_at[0], m->grain_at[1] };
    u32 grain_part[2] = { m->grain_part[0], m->grain_part[1] };
    u32 wrapped = 0;
    u32 limit = length << 16;                             // the loop's end as a place (0 for all the ring: it comes round)

    // Most blocks: nothing comes up or goes down in them but the grains' own shares, and nothing is added to the loop.
    // They are made pass by pass (above); all others frame by frame (below). Both give the same, to the bit.
    u32 quick = 0;
    if (MOODY_QUICK && apart && frames == (u32)MOODY_FRAMES) {
        if (state == (u32)MOODY_LISTENS && play_gain == 0) quick = 1;
        else if (state == (u32)MOODY_PLAYS && play_gain == (u32)MOODY_ONE && !dub && dub_gain == 0 && grain_gain == grain_goal) quick = 2;
    }
    if (quick) {                                          // the sound's share, at the block's end
        u32 far = (u32)MOODY_RAMP * (u32)MOODY_FRAMES;
        cut = cut < cut_goal ? (cut + far > cut_goal ? cut_goal : cut + far) : cut > cut_goal + far ? cut - far : cut_goal;
    }
    if (quick == 1u) {
        int was_left = in_left, was_right = in_right;
        if (smooth != (u32)MOODY_ONE) {
            in_left = moody_low_run(left, smooth, in_left);
            in_right = moody_low_run(right, smooth, in_right);
        } else {
            in_left = left[MOODY_FRAMES - 1];
            in_right = right[MOODY_FRAMES - 1];
        }
        u32 begun = write_part;
        for (u32 side = 0; side < 2u; ++side) {
            int* slots = side ? ring_right : ring_left;
            int* sound = side ? right : left;
            int was = side ? was_right : was_left;
            u32 slot = write_at, p = begun;
            for (u32 i = 0; i < (u32)MOODY_FRAMES; ++i) {
                int now = sound[i];
                u32 f = p + rate;
                for (u32 way = 65536u; way <= f; way += 65536u) {
                    slot = (slot + 1u) & (u32)MOODY_MASK;
                    slots[slot] = moody_between(was, now, ((way - p) * rate_over) >> 16);
                }
                p = f & 0xffffu;
                was = now;
                sound[i] = 0;
            }
        }
        u32 gone = begun + rate * (u32)MOODY_FRAMES;
        write_at = (write_at + (gone >> 16)) & (u32)MOODY_MASK;
        write_part = gone & 0xffffu;
        filled += gone >> 16;
        if (filled > (u32)MOODY_SLOTS) filled = MOODY_SLOTS;
    } else if (quick == 2u) {
        in_left = moody_low_end(left, smooth, in_left);
        in_right = moody_low_end(right, smooth, in_right);
        if (grain_goal == 0) {                            // the tape
            int far = step * (int)MOODY_FRAMES, reach = ((int)part + far) >> 16;
            int first = at + (reach < 0 ? reach : 0) - 1, last = at + (reach > 0 ? reach : 0) + 1;
            u32 slot = (start + (u32)at) & (u32)MOODY_MASK;
            int low_slot = (int)slot + first - at, high_slot = (int)slot + last - at;
            if (first >= (int)fade_slots && last + (int)fade_slots < (int)length && low_slot >= 0 && high_slot + 1 < (int)MOODY_SLOTS) {
                moody_read_line(ring_left + slot, (int)part, step, left, MOODY_FRAMES);
                moody_read_line(ring_right + slot, (int)part, step, right, MOODY_FRAMES);
                at += reach;
                part = (u32)((int)part + far) & 0xffffu;
            } else {
                for (u32 i = 0; i < (u32)MOODY_FRAMES; ++i) {
                    u32 s = (start + (u32)at) & (u32)MOODY_MASK, next = (s + 1u) & (u32)MOODY_MASK, t = part >> 1;
                    u32 edge = MOODY_ONE;
                    if ((u32)at < fade_slots) edge = (((u32)at << 16) | part) >> (fade + 1u);
                    else if (length - (u32)at <= fade_slots) edge = (((length - (u32)at) << 16) - part) >> (fade + 1u);
                    left[i] = moody_times(moody_between(ring_left[s], ring_left[next], t), edge);
                    right[i] = moody_times(moody_between(ring_right[s], ring_right[next], t), edge);
                    int f = (int)part + step;
                    at += f >> 16;
                    part = (u32)f & 0xffffu;
                    if (at >= (int)length) { at -= (int)length; wrapped = 1; }
                    else if (at < 0) { at += (int)length; wrapped = 1; }
                }
            }
        } else {                                          // the grains, or the bursts' voices: from one that begins to the next
            // Work, not on the stack (the audio thread has little): the last of the memory, which the smear's
            // delays do not reach.
            u32* const work = (u32*)ring + (MOODY_BYTES >> 2) - 2 * MOODY_FRAMES;
            u32* const share[2] = { work, work + MOODY_FRAMES };
            u32 done = 0;
            while (done < (u32)MOODY_FRAMES) {
                u32 n = 0, most = (u32)MOODY_FRAMES - done, begins = 0;
                if (burst) {
                    if (burst_left != 0 && burst_left < most) most = burst_left;   // the step after these frames
                    if (burst_left == 0) most = 1;        // the next step comes with this frame
                    u32 falls = burst_sound != 0 && burst_sound <= most ? 1u : 0u;
                    if (falls) most = burst_sound;
                    n = most;
                    for (u32 g = 0; g < 2u; ++g) {
                        u32 v = voice[g], to = voice_goal[g];
                        u32* out = share[g];
                        for (u32 i = 0; i < n; ++i) {
                            v = v < to ? v + (u32)MOODY_VOICE_RAMP : v > to ? v - (u32)MOODY_VOICE_RAMP : v;
                            out[i] = v;
                        }
                        voice[g] = v;
                    }
                } else {
                    u32* one = share[0];
                    u32* two = share[1];
                    u32 before;
                    do {
                        u32 up = (phase ^ (u32)((int)phase >> 31)) >> 16;
                        u32 more = (bend * ((up * ((u32)MOODY_ONE - up)) >> 15)) >> 15;
                        *one++ = up + more;
                        *two++ = (u32)MOODY_ONE - up + more;
                        before = phase;
                        phase += phase_step;
                        ++n;
                    } while (n < most && (int)(before ^ phase) >= 0);
                    begins = (int)(before ^ phase) < 0 ? 1u + (phase < before ? 0u : 1u) : 0u;
                }
                // Too quiet to be heard is not read: a burst's voice that rests.
                for (u32 g = 0; g < 2u; ++g) {
                    if (burst && voice[g] == 0 && share[g][0] == 0) {
                        moody_go(&grain_at[g], &grain_part[g], (int)(grain_rate[g] * n), (int)length);
                        if (g == 0) for (u32 i = done; i < done + n; ++i) left[i] = right[i] = 0;
                    } else moody_grain_run(ring, start, length, fade, &grain_at[g], &grain_part[g], grain_rate[g], share[g], left + done, right + done, n, g);
                }
                wrapped |= moody_go(&at, &part, step * (int)n, (int)length);
                done += n;
                if (burst) {
                    if (burst_left == 0) {
                        if (++burst_step >= count) burst_step = 0;
                        u32 sound = burst_step, speed_now = rate, wild = 0;
                        if (wild_owed | wild_held) {
                            seed = seed * 1664525u + 1013904223u;
                            u32 chance = seed >> 16, pitch = (chance >> 8) & 3u;
                            sound = ((chance & 255u) * count) >> 8;
                            speed_now = pitch == 0 ? rate >> 1 : pitch == 1 ? rate + (rate >> 1) : pitch == 2 ? rate << 1 : rate;
                            wild_owed = 0;
                            wild = pitch + 1u;
                        }
                        m->burst_now = sound;
                        m->burst_wild = wild;
                        ++m->burst_beats;
                        u32 begin = m->burst_at[sound], end = sound + 1u < count ? m->burst_at[sound + 1u] : length;
                        if (begin >= length) begin = 0;
                        if (end > length || end <= begin) end = length;
                        u32 early = (((u32)MOODY_VOICE_FRAMES * speed_now) >> 16) + 1u;
                        u32 sound_frames = moody_over((end - begin + early) << 12, speed_now >> 4);
                        begin = begin >= early ? begin - early : begin + length - early;
                        burst_voice ^= 1u;
                        grain_at[burst_voice] = begin < length ? (int)begin : 0;
                        grain_part[burst_voice] = 0;
                        grain_rate[burst_voice] = speed_now;
                        voice_goal[burst_voice] = MOODY_ONE;
                        voice_goal[burst_voice ^ 1u] = 0;
                        burst_sound = sound_frames > 2u * (u32)MOODY_VOICE_FRAMES ? sound_frames - (u32)MOODY_VOICE_FRAMES : (u32)MOODY_VOICE_FRAMES;
                        burst_part += step_frames;
                        burst_left = burst_part >> 8;
                        burst_part &= 255u;
                    }
                    burst_left -= n;
                    if (burst_sound != 0) { burst_sound -= n; if (burst_sound == 0) voice_goal[burst_voice] = 0; }
                } else {
                    if (stretch) moody_go(&stretch_at, &stretch_part, head_step * (int)n, (int)length);
                    if (begins) {
                        u32 g = begins - 1u;
                        seed = seed * 1664525u + 1013904223u;
                        int begin = (stretch ? stretch_at : at) + (int)(((seed >> 16) * stray) >> 16);
                        if (begin >= (int)length) begin -= (int)length;
                        grain_at[g] = begin;
                        grain_part[g] = stretch ? stretch_part : part;
                    }
                }
            }
        }
        if (smooth != (u32)MOODY_ONE) {
            out_left = moody_low_run(left, smooth, out_left);
            out_right = moody_low_run(right, smooth, out_right);
        } else {
            out_left = left[MOODY_FRAMES - 1];
            out_right = right[MOODY_FRAMES - 1];
        }
        if (!colour) {
            for (u32 i = 0; i < (u32)MOODY_FRAMES; ++i) left[i] = moody_times(left[i], wet);
            for (u32 i = 0; i < (u32)MOODY_FRAMES; ++i) right[i] = moody_times(right[i], wet);
        }
    }
    if (!quick) for (u32 i = 0; i < frames; ++i) {
        int xl = left[i], xr = right[i];
        int was_left = in_left, was_right = in_right;
        if (smooth == (u32)MOODY_ONE) {
            in_left = xl;
            in_right = xr;
        } else {
            in_left = moody_add(moody_times(in_left, (u32)MOODY_ONE - smooth), moody_times(xl, smooth));
            in_right = moody_add(moody_times(in_right, (u32)MOODY_ONE - smooth), moody_times(xr, smooth));
        }

        if (state == (u32)MOODY_LISTENS) {                 // every slot the head passes in this frame is written
            u32 f = write_part + rate, slots = f >> 16;
            for (u32 j = 1; j <= slots; ++j) {
                u32 t = (((j << 16) - write_part) * rate_over) >> 16;
                u32 slot = (write_at + j) & (u32)MOODY_MASK;
                ring_left[slot] = moody_between(was_left, in_left, t);
                ring_right[slot] = moody_between(was_right, in_right, t);
            }
            write_at = (write_at + slots) & (u32)MOODY_MASK;
            write_part = f & 0xffffu;
            filled += slots;
            if (filled > (u32)MOODY_SLOTS) filled = MOODY_SLOTS;
        }

        // The sound's share, on its way to the mix's (6 ms from all to none).
        cut = cut < cut_goal ? (cut + (u32)MOODY_RAMP > cut_goal ? cut_goal : cut + (u32)MOODY_RAMP) : cut > cut_goal + (u32)MOODY_RAMP ? cut - (u32)MOODY_RAMP : cut_goal;
        if (state != (u32)MOODY_PLAYS && play_gain == 0) { // no loop is heard: the sound alone
            if (colour) {
                if (!apart) { dry_left[i] = moody_times(xl, (u32)MOODY_ONE - cut); dry_right[i] = moody_times(xr, (u32)MOODY_ONE - cut); }
                left[i] = right[i] = 0;
                continue;
            }
            left[i] = apart ? 0 : moody_times(xl, (u32)MOODY_ONE - cut);
            right[i] = apart ? 0 : moody_times(xr, (u32)MOODY_ONE - cut);
            continue;
        }

        int yl = 0, yr = 0;                               // the loop as read
        if (grain_gain != (u32)MOODY_ONE) {
            // Under the head, between two slots.
            u32 slot = (start + (u32)at) & (u32)MOODY_MASK, next = (slot + 1u) & (u32)MOODY_MASK, t = part >> 1;
            yl = moody_between(ring_left[slot], ring_left[next], t);
            yr = moody_between(ring_right[slot], ring_right[next], t);
            // Its two ends: up from nothing at the start, down to nothing at the end.
            u32 edge = MOODY_ONE;
            if ((u32)at < fade_slots) edge = (((u32)at << 16) | part) >> (fade + 1u);
            else if (length - (u32)at <= fade_slots) edge = (((length - (u32)at) << 16) - part) >> (fade + 1u);
            u32 heard = (edge * play_gain) >> 15;
            yl = moody_times(yl, heard);
            yr = moody_times(yr, heard);
        }
        if ((grain_gain | grain_goal) != 0) {
            // The two grains. The first's share goes up over the first half of its life and down over the second;
            // the second has what is left of one; both are given more where they cross, by `bend`. Each is brought
            // down at the loop's two ends as the plain loop is, and reads on at the clock's speed.
            // In bursts they are the two voices, each as much as it has come up or gone down.
            u32 up = (phase ^ (u32)((int)phase >> 31)) >> 16;
            u32 more = (bend * ((up * ((u32)MOODY_ONE - up)) >> 15)) >> 15;
            u32 share[2] = { up + more, (u32)MOODY_ONE - up + more };
            if (burst) {
                for (u32 g = 0; g < 2u; ++g) {
                    voice[g] = voice[g] < voice_goal[g] ? voice[g] + (u32)MOODY_VOICE_RAMP : voice[g] > voice_goal[g] ? voice[g] - (u32)MOODY_VOICE_RAMP : voice[g];
                    share[g] = voice[g];
                }
            }
            int gl = 0, gr = 0;
            for (u32 g = 0; g < 2u; ++g) {
                u32 place = ((u32)grain_at[g] << 16) | grain_part[g], left_over = limit - place;
                u32 edge = (place < left_over ? place : left_over) >> (fade + 1u);
                if (edge > (u32)MOODY_ONE) edge = MOODY_ONE;
                u32 heard = (((share[g] * edge) >> 15) * play_gain) >> 15;
                u32 slot = (start + (u32)grain_at[g]) & (u32)MOODY_MASK, next = (slot + 1u) & (u32)MOODY_MASK, t = grain_part[g] >> 1;
                gl = moody_add(gl, moody_times(moody_between(ring_left[slot], ring_left[next], t), heard));
                gr = moody_add(gr, moody_times(moody_between(ring_right[slot], ring_right[next], t), heard));
                int f = (int)(grain_part[g] + grain_rate[g]);
                grain_at[g] += f >> 16;
                grain_part[g] = (u32)f & 0xffffu;
                if (grain_at[g] >= (int)length) grain_at[g] -= (int)length;
                else if (grain_at[g] < 0) grain_at[g] += (int)length;
            }
            if (grain_gain == (u32)MOODY_ONE) {
                yl = gl;
                yr = gr;
            } else {
                yl = moody_add(moody_times(yl, (u32)MOODY_ONE - grain_gain), moody_times(gl, grain_gain));
                yr = moody_add(moody_times(yr, (u32)MOODY_ONE - grain_gain), moody_times(gr, grain_gain));
            }
            grain_gain = grain_gain < grain_goal ? grain_gain + (u32)MOODY_RAMP : grain_gain > grain_goal ? grain_gain - (u32)MOODY_RAMP : grain_gain;
        }
        if (smooth == (u32)MOODY_ONE) {
            out_left = yl;
            out_right = yr;
        } else {
            out_left = moody_add(moody_times(out_left, (u32)MOODY_ONE - smooth), moody_times(yl, smooth));
            out_right = moody_add(moody_times(out_right, (u32)MOODY_ONE - smooth), moody_times(yr, smooth));
        }

        // The head moves; while the knob is held, what comes in is added to every slot it passes.
        if (dub) { dub_gain += (u32)MOODY_RAMP; if (dub_gain > (u32)MOODY_ONE) dub_gain = MOODY_ONE; }
        else dub_gain = dub_gain > (u32)MOODY_RAMP ? dub_gain - (u32)MOODY_RAMP : 0u;
        int f = (int)part + step, whole = f >> 16;
        if (dub_gain != 0) {
            int first, last;                              // the slots passed, counted on past the loop's ends
            if (step > 0) { first = at + 1; last = at + whole; }
            else { first = at + whole + ((f & 0xffff) ? 1 : 0); last = at - (part == 0 ? 1 : 0); }
            for (int s = first; s <= last; ++s) {
                u32 way = step > 0 ? ((u32)(s - at) << 16) - part : ((u32)(at - s) << 16) + part;
                u32 into = (way * step_over) >> 16;
                if (into > (u32)MOODY_ONE) into = MOODY_ONE;
                int w = s >= (int)length ? s - (int)length : s < 0 ? s + (int)length : s;
                u32 under = (start + (u32)w) & (u32)MOODY_MASK;
                ring_left[under] = moody_add(ring_left[under], moody_times(moody_between(was_left, in_left, into), dub_gain));
                ring_right[under] = moody_add(ring_right[under], moody_times(moody_between(was_right, in_right, into), dub_gain));
            }
        }
        at += whole;
        part = (u32)f & 0xffffu;
        if (at >= (int)length) { at -= (int)length; wrapped = 1; }
        else if (at < 0) { at += (int)length; wrapped = 1; }
        // In bursts: the next step when this one is over, played by the voice that rests while the other goes down.
        // It is the loop's next sound, from just before its place and at the clock; or, stirred, any of its sounds,
        // an octave under the clock, a fifth over it, an octave over it or at it. The voice goes down where its
        // sound ends, if the step lasts longer.
        if (burst && (grain_gain | grain_goal) != 0) {
            if (burst_left == 0) {
                if (++burst_step >= count) burst_step = 0;
                u32 sound = burst_step, speed_now = rate, wild = 0;
                if (wild_owed | wild_held) {
                    seed = seed * 1664525u + 1013904223u;
                    u32 chance = seed >> 16, pitch = (chance >> 8) & 3u;
                    sound = ((chance & 255u) * count) >> 8;
                    speed_now = pitch == 0 ? rate >> 1 : pitch == 1 ? rate + (rate >> 1) : pitch == 2 ? rate << 1 : rate;
                    wild_owed = 0;
                    wild = pitch + 1u;
                }
                m->burst_now = sound;
                m->burst_wild = wild;
                ++m->burst_beats;
                u32 begin = m->burst_at[sound], end = sound + 1u < count ? m->burst_at[sound + 1u] : length;
                if (begin >= length) begin = 0;
                if (end > length || end <= begin) end = length;
                u32 early = (((u32)MOODY_VOICE_FRAMES * speed_now) >> 16) + 1u;   // the voice is up when it is at the place
                u32 sound_frames = moody_over((end - begin + early) << 12, speed_now >> 4);
                begin = begin >= early ? begin - early : begin + length - early;
                burst_voice ^= 1u;
                grain_at[burst_voice] = begin < length ? (int)begin : 0;
                grain_part[burst_voice] = 0;
                grain_rate[burst_voice] = speed_now;
                voice_goal[burst_voice] = MOODY_ONE;
                voice_goal[burst_voice ^ 1u] = 0;
                burst_sound = sound_frames > 2u * (u32)MOODY_VOICE_FRAMES ? sound_frames - (u32)MOODY_VOICE_FRAMES : (u32)MOODY_VOICE_FRAMES;
                burst_part += step_frames;
                burst_left = burst_part >> 8;
                burst_part &= 255u;
            }
            --burst_left;
            if (burst_sound != 0 && --burst_sound == 0) voice_goal[burst_voice] = 0;
        }
        // The stretch's head moves; a grain that has gone down begins again where the head is now, or a little on.
        if (!burst && (grain_gain | grain_goal) != 0) {
            int from_at = at;
            u32 from_part = part;
            if (stretch) {
                int fs = (int)stretch_part + head_step;
                stretch_at += fs >> 16;
                stretch_part = (u32)fs & 0xffffu;
                if (stretch_at >= (int)length) stretch_at -= (int)length;
                else if (stretch_at < 0) stretch_at += (int)length;
                from_at = stretch_at;
                from_part = stretch_part;
            }
            u32 before = phase;
            phase += phase_step;
            if ((int)(before ^ phase) < 0) {              // through the end of a life, or through its middle
                u32 g = phase < before ? 0u : 1u;
                seed = seed * 1664525u + 1013904223u;
                int begin = from_at + (int)(((seed >> 16) * stray) >> 16);
                if (begin >= (int)length) begin -= (int)length;
                grain_at[g] = begin;
                grain_part[g] = from_part;
            }
        }

        if (colour) {
            if (!apart) { dry_left[i] = moody_times(xl, (u32)MOODY_ONE - cut); dry_right[i] = moody_times(xr, (u32)MOODY_ONE - cut); }
            left[i] = out_left;
            right[i] = out_right;
        } else if (apart) {
            left[i] = moody_times(out_left, wet);
            right[i] = moody_times(out_right, wet);
        } else {
            left[i] = moody_add(moody_times(xl, (u32)MOODY_ONE - cut), moody_times(out_left, wet));
            right[i] = moody_add(moody_times(xr, (u32)MOODY_ONE - cut), moody_times(out_right, wet));
        }

        if (state == (u32)MOODY_PLAYS) { play_gain += (u32)MOODY_RAMP; if (play_gain > (u32)MOODY_ONE) play_gain = MOODY_ONE; }
        else play_gain = play_gain > (u32)MOODY_RAMP ? play_gain - (u32)MOODY_RAMP : 0u;
    }

    m->write_at = write_at;
    m->write_part = write_part;
    m->filled = filled;
    m->at = at;
    m->part = part;
    m->play_gain = play_gain;
    m->cut = cut;
    m->dub_gain = dub_gain;
    m->in_left = in_left;
    m->in_right = in_right;
    m->out_left = out_left;
    m->out_right = out_right;
    m->grain_gain = grain_gain;
    m->grain_phase = phase;
    m->seed = seed;
    m->stretch_at = stretch_at;
    m->stretch_part = stretch_part;
    m->wrapped = wrapped;
    for (u32 g = 0; g < 2u; ++g) {
        m->voice[g] = voice[g];
        m->voice_goal[g] = voice_goal[g];
        m->voice_rate[g] = grain_rate[g];
    }
    m->burst_voice = burst_voice;
    m->burst_step = burst_step;
    m->burst_left = burst_left;
    m->burst_part = burst_part;
    m->burst_sound = burst_sound;
    m->wild_owed = wild_owed;
    m->grain_at[0] = grain_at[0];
    m->grain_at[1] = grain_at[1];
    m->grain_part[0] = grain_part[0];
    m->grain_part[1] = grain_part[1];
    if (!colour) return;

    // The block holds the loop as read. The dirt and the mask: how far and how hard is worked out every four
    // frames, the wave is bent frame by frame; the mask's hold moves over the block.
    u32 env = m->mask_env;
    if ((masks | env | mask_goal | dirt) != 0) {
        int vary = moody_held(k->depth, 0, MOODY_PERCENT) - (int)MOODY_DEPTH_NONE;
        // How much of the loop the mask takes (the variance's way from the middle), and how hard where it does.
        u32 takes = (u32)(vary < 0 ? -vary : vary) * 656u, always = (dirt * dirt * 53687u) >> 14;
        if (takes > (u32)MOODY_ONE) takes = MOODY_ONE;
        if (dirt == (u32)MOODY_PERCENT) always = MOODY_ONE;
        u32 hard = takes == 0 ? 0u : 19661u + ((takes * 13107u) >> 15);
        u32 bends = vary > 0 ? (((u32)MOODY_ONE - always) * hard) >> 15 : 0u, crushes = vary < 0 ? hard : 0u;
        u32 under = (takes * takes) >> 15;                // how far under the loudest the loop may be and still break
        // The dirt's own part of how far the ceiling comes down: an eighth from a 16th of the way on, a 16th more
        // by the end.
        u32 dirt_down = ((always >= 2048u ? (u32)MOODY_ONE : always << 4) >> 3) + (always >> 4);
        u32 peak = m->mask_peak, level = m->mask_level, most = m->mask_most, gate = m->mask_gate;
        if ((env | mask_goal | always) == 0) {
            // Nothing breaks: only how loud the loop is is kept, for when something does.
            for (u32 i = 0; i < frames; ++i) {
                u32 size = moody_size(left[i]), other = moody_size(right[i]);
                if (other > size) size = other;
                peak -= peak >> 9;
                if (size > peak) peak = size;
            }
            level -= level >> 6;
            if (peak > level) level = peak;
            most -= most >> 12;
            if (level > most) most = level;
            u32 edge = most > 0x7fffffffu ? 0x7fffffffu : most;
            edge -= (u32)moody_times((int)edge, under);
            gate = level >= edge ? (u32)MOODY_ONE : 0u;
            m->mask_hold = 0;
        } else {
            int env_step = moody_part((int)mask_goal - (int)env, 4);
            u32 hold = m->mask_hold, seed = m->mask_seed;
            int held_left = m->mask_held[0], held_right = m->mask_held[1];
            // The crush's grid for this block: the power of two under a half of how loud the loop is, times how hard.
            u32 grid = 0;
            if (crushes != 0) {
                u32 far = (((env > mask_goal ? env : mask_goal) * crushes) >> 15), aim = (u32)moody_times((int)(peak > 0x7fffffffu ? 0x7fffffffu : peak) >> 1, far);
                if (aim >= 4096u) { grid = 4096u; while (grid << 1 <= aim) grid <<= 1; }
            }
            u32 a = 0, c = 0, ducked = MOODY_ONE;
            int dead = 0, drive = 0, low = 0, top = 0;
            for (u32 i = 0; i < frames; ++i) {
                int l = left[i], r = right[i];
                u32 size = moody_size(l), other = moody_size(r);
                if (other > size) size = other;
                peak -= peak >> 9;
                if (size > peak) peak = size;
                if ((i & 3u) == 0) {
                    env = (u32)((int)env + env_step);
                    level -= level >> 10;
                    if (peak > level) level = peak;
                    most -= most >> 16;
                    if (level > most) most = level;
                    // The mask's edge: under the loudest by as much as the mask takes of the loop.
                    u32 edge = most > 0x7fffffffu ? 0x7fffffffu : most;
                    edge -= (u32)moody_times((int)edge, under);
                    gate = level >= edge ? (gate + 1024u > (u32)MOODY_ONE ? (u32)MOODY_ONE : gate + 1024u) : (gate > 1024u ? gate - 1024u : 0u);
                    u32 open = (env * gate) >> 15;
                    a = always + ((open * bends) >> 15);
                    c = (open * crushes) >> 15;
                    if (a != 0) {
                        int high = (int)(peak > 0x7fffffffu ? 0x7fffffffu : peak);
                        u32 nearer = a >= 2048u ? (u32)MOODY_ONE : a << 4;
                        u32 share = (u32)MOODY_ONE - (nearer >> 2) - (((a - always) * 3u) >> 3) - dirt_down;
                        seed = seed * 1664525u + 1013904223u;
                        u32 rough = (u32)MOODY_ONE - (((seed >> 17) * (a >> 1)) >> 15);
                        int ceiling = moody_times(moody_times(high, share), rough);
                        top = ceiling >> 6;
                        low = (moody_times(ceiling >> 2, nearer) - ceiling) >> 6;
                        dead = moody_times(high >> 2, a);
                        drive = (int)(((((u32)MOODY_ONE + 15u * a) >> 5) * rough) >> 15);
                    }
                    ducked = (u32)MOODY_ONE - (c >> 2) - (c >> 3);
                }
                if (a != 0) {
                    l = moody_bent(l, dead, drive, low, top);
                    r = moody_bent(r, dead, drive, low, top);
                }
                if (c != 0) {
                    if (hold == 0) {
                        held_left = l;
                        held_right = r;
                        hold = 1u + ((c * 15u) >> 15);
                    }
                    --hold;
                    l = held_left;
                    r = held_right;
                    if (grid != 0) {
                        l = (int)((u32)moody_add(l, (int)(grid >> 1)) & ~(grid - 1u));
                        r = (int)((u32)moody_add(r, (int)(grid >> 1)) & ~(grid - 1u));
                    }
                    l = moody_times(l, ducked);
                    r = moody_times(r, ducked);
                } else hold = 0;
                left[i] = l;
                right[i] = r;
            }
            m->mask_hold = hold;
            m->mask_held[0] = held_left;
            m->mask_held[1] = held_right;
            m->mask_seed = seed;
        }
        m->mask_env = mask_goal;
        m->mask_peak = peak;
        m->mask_level = level;
        m->mask_most = most;
        m->mask_gate = gate;
    }

    // The smear, at a quarter of the frames: four frames of both sides are one, dulled first, in 14 bits.
    if (smears) {
        short* i1 = smear_line;
        short* i2 = i1 + MOODY_SMEAR_I1;
        short* i3 = i2 + MOODY_SMEAR_I2;
        short* i4 = i3 + MOODY_SMEAR_I3;
        short* a1 = i4 + MOODY_SMEAR_I4;
        short* a2 = a1 + MOODY_SMEAR_A1;
        short* a3 = a2 + MOODY_SMEAR_A2;
        short* a4 = a3 + MOODY_SMEAR_A3;
        short* b1 = a4 + MOODY_SMEAR_A4;
        short* b2 = b1 + MOODY_SMEAR_B1;
        short* b3 = b2 + MOODY_SMEAR_B2;
        short* b4 = b3 + MOODY_SMEAR_B3;
        u32* at = m->smear_at;
        int damp_a = m->smear_damp[0], damp_b = m->smear_damp[1], was_left = m->smear_was[0], was_right = m->smear_was[1], low = m->smear_low;
        int round = 11469 + (int)smear * 180;             // how much goes round: 0.35 to 0.9
        // How much of it is heard: more with more smear, less where more goes round; fading at the end.
        int level = (int)smear * (MOODY_SMEAR_LEVEL - (int)smear * MOODY_SMEAR_LESS) >> 8;
        if (level < 0) level = 0;
        if (m->smear_live < (u32)MOODY_SMEAR_FADES) level = (level * (int)m->smear_live) >> 10;
        u32 keep = (u32)MOODY_ONE - ((smear * smear * 53687u) >> 14);
        if (smear == (u32)MOODY_PERCENT) keep = 0;
        // The mix is made here too (and not below): the loop's share of what is kept and of what is smeared.
        if (wet < (u32)MOODY_ONE) {
            level = (level * (int)wet) >> 15;
            keep = (keep * wet) >> 15;
        }
        int x[MOODY_SMEAR_RUN], end_a[MOODY_SMEAR_RUN], end_b[MOODY_SMEAR_RUN], heard_left[MOODY_SMEAR_RUN], heard_right[MOODY_SMEAR_RUN];
        for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
            int sum = 0;
            for (u32 j = n * 4u; j < n * 4u + 4u; ++j) {
                low += ((((left[j] >> 17) + (right[j] >> 17)) - low) * 3) >> 3;
                sum += low;
            }
            x[n] = sum >> 4;
        }
        moody_gives_run(i1, &at[0], MOODY_SMEAR_I1, x, 22938);
        moody_gives_run(i2, &at[1], MOODY_SMEAR_I2, x, 22938);
        moody_gives_run(i3, &at[2], MOODY_SMEAR_I3, x, 20480);
        moody_gives_run(i4, &at[3], MOODY_SMEAR_I4, x, 20480);
        moody_read_run(a4, at[7], MOODY_SMEAR_A4, end_a);
        moody_read_run(b4, at[11], MOODY_SMEAR_B4, end_b);
        // Each half: what came out of the other's end goes in with the sound; the delay whose length moves (a
        // triangle of 0 to MOODY_SMEAR_MOVES slots, one in 2 s and one in 2.7 s), the long delay, the dulling,
        // the short delay, and into its own end.
        for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
            end_b[n] = x[n] + ((end_b[n] * round) >> 15);  // goes into the first half
            end_a[n] = x[n] + ((end_a[n] * round) >> 15);  // goes into the second
        }
        moody_gives_moved_run(a1, &at[4], MOODY_SMEAR_A1, (u32)MOODY_SMEAR_A1_LONG << 8, &m->smear_turn[0], 194783u, 0u, end_b, 22938);
        moody_gives_moved_run(b1, &at[8], MOODY_SMEAR_B1, (u32)MOODY_SMEAR_B1_LONG << 8, &m->smear_turn[1], 144140u, 0x8000u, end_a, 22938);
        moody_swap_run(a2, &at[5], MOODY_SMEAR_A2, end_b);
        moody_swap_run(b2, &at[9], MOODY_SMEAR_B2, end_a);
        for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
            int da = end_b[n] - damp_a, db = end_a[n] - damp_b;
            damp_a += da - (da >> 2);
            damp_b += db - (db >> 2);
            end_b[n] = damp_a;
            end_a[n] = damp_b;
        }
        moody_gives_run(a3, &at[6], MOODY_SMEAR_A3, end_b, 16384);
        moody_gives_run(b3, &at[10], MOODY_SMEAR_B3, end_a, 16384);
        moody_write_run(a4, &at[7], MOODY_SMEAR_A4, end_b);
        moody_write_run(b4, &at[11], MOODY_SMEAR_B4, end_a);
        // What is heard: four places of the long delays left, four right.
        for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) heard_left[n] = heard_right[n] = 0;
        moody_tap_run(a2, at[5], MOODY_SMEAR_A2, 601, heard_left, 0);
        moody_tap_run(a4, at[7], MOODY_SMEAR_A4, 1213, heard_left, 0);
        moody_tap_run(b2, at[9], MOODY_SMEAR_B2, 1433, heard_left, 1);
        moody_tap_run(b4, at[11], MOODY_SMEAR_B4, 349, heard_left, 0);
        moody_tap_run(b2, at[9], MOODY_SMEAR_B2, 467, heard_right, 0);
        moody_tap_run(b4, at[11], MOODY_SMEAR_B4, 1129, heard_right, 0);
        moody_tap_run(a2, at[5], MOODY_SMEAR_A2, 1571, heard_right, 1);
        moody_tap_run(a4, at[7], MOODY_SMEAR_A4, 281, heard_right, 0);
        // Back to all the frames: by a straight line from the last quarter frame to this.
        for (u32 n = 0; n < (u32)MOODY_SMEAR_RUN; ++n) {
            int wet_left = moody_held(moody_held(heard_left[n], -65535, 65535) * level, -0x07ffffff, 0x07ffffff) * 16;
            int wet_right = moody_held(moody_held(heard_right[n], -65535, 65535) * level, -0x07ffffff, 0x07ffffff) * 16;
            int step_left = (wet_left >> 2) - (was_left >> 2), step_right = (wet_right >> 2) - (was_right >> 2);
            for (u32 j = n * 4u; j < n * 4u + 4u; ++j) {
                was_left += step_left;
                was_right += step_right;
                int kept_left = moody_add(moody_times(left[j], keep), was_left), kept_right = moody_add(moody_times(right[j], keep), was_right);
                left[j] = apart ? kept_left : moody_add(dry_left[j], kept_left);
                right[j] = apart ? kept_right : moody_add(dry_right[j], kept_right);
            }
            was_left = wet_left;
            was_right = wet_right;
        }
        m->smear_damp[0] = damp_a; m->smear_damp[1] = damp_b;
        m->smear_was[0] = was_left; m->smear_was[1] = was_right;
        m->smear_low = low;
        return;
    }

    // And the mix, as the frames above make it without the three.
    for (u32 i = 0; i < frames; ++i) {
        if (apart) {
            left[i] = moody_times(left[i], wet);
            right[i] = moody_times(right[i], wet);
        } else {
            left[i] = moody_add(dry_left[i], moody_times(left[i], wet));
            right[i] = moody_add(dry_right[i], moody_times(right[i], wet));
        }
    }
}

#endif
