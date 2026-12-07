// genloss, a worn tape machine taken apart: the part that makes the sound, with nothing of the unit in it.
//
// The same file is compiled into the pack (genloss.cpp) and into the programs that run on a computer
// (tests/genloss_host.cpp, tests/genloss_test.cpp), so that what is heard on the computer is what the unit plays,
// bit for bit.
//
// The parts follow what the manual of Chase Bliss's Generation Loss MKII says each part of that pedal does, and in
// its order: saturation, then wow and flutter, then the machine's own colour, then the failures. Wow, flutter and
// the failures are set by what one such pedal did to two steady tones (measure/, 2026-12-06: model off, each knob
// alone at four places); the machines' colours and the hiss by what it did to noise and to silence in each of its
// models (the second session, the same day). How far the saturation goes is this pack's own still.
//
// The way of the sound, for each side:
//   in        Q1.31, taken down to 28 bits so that the sums below have room
//   drive     the gain into the tape, 0.5 to 16 (`saturate`), less on a machine that runs cooler: at the most
//             nearly everything is held at the tape's most, which is what is heard as clipping
//   memory    the tape remembers: a part of the sound is held back until the sound has moved by more than a small
//             width (the loop of a magnet's hysteresis, as one play operator). None of it at `saturate` 0, little
//             over the first half; more of it, and the sound turns gritty and gated, as on a machine set up wrong
//   tape      y = x - x^3 / 8: soft, odd, level at |x| = 1.633
//   level     what the drive added taken off again, in part; and a drop. Moved frame by frame
//   pop       a small thump now and then, heard with no sound going in too
//   hiss      the tape's own noise (`hiss`), the pedal's band by band (between white and pink), each side its own,
//             put onto the tape: the machine colours it as it colours the sound, a crinkle dulls it, a drop does
//             not take it
//   echo      the pedal's own, on the way onto the tape: the sound once more 4 ms on, a fifth as loud. A comb of
//             3.7 dB every 247 Hz, in every model and with the model off, in the hiss too; it does not move with
//             the pitch (the pedal's 1 kHz stays as loud to a tenth of a dB while its wow moves it)
//   line      a line the head reads at a distance that moves: wow, flutter, a snag. Read between frames with a
//             curve through four of them (Catmull-Rom). Each frame is written twice, a line's length apart: four
//             frames in a row never meet the line's end
//   colour    the machine: two high passes, a resonance (a head's bump, a small speaker's honk), an edge (a second
//             resonant filter: a low pass of two poles, or a notch), two low passes, and a gain. The owner's own
//             high pass and low pass narrow the band further, never widen it. The low passes close for a moment
//             when the tape crinkles, and a little with each event of wow
//   mix       in x (1 - mix) + tape x mix
// Both sides read at the same distance and fail together: one tape, one transport.
//
// All that moves is worked out once a block (a 689th of a second) and moved to frame by frame, so nothing steps.
// The knobs are laid out for use: for wow and flutter 0 to 70 is the pedal's knob from its least to 12 o'clock and
// 70 to 100 the rest; for failure 0 to 90 is, and the first half of the knob is a tape that fails a little.
//
// Wow is not a drift. The pitch rests, and now and then it leaves and comes back: one event, 0.06 to 0.5 s long,
// rounded, its peak anywhere from a fifth to four fifths of its length, and always as deep as the knob says: down by
// `deep`, or up by half of that. Then a rest of about a second at a low `wow`, a tenth at the most. The pedal:
// 1 hundredth down at 9 o'clock, 4.6 at 12, 8.2 at 3, 9.9 at the most; the events as long at every place.
//   The pedal loses the time its dips cost (its pitch is 0.37 hundredths low on the average at 12 o'clock, and its
// sound no later). A line cannot: here the head falls behind with every dip and comes back slowly, a 2000th of the
// way each block, which is a pitch a few thousandths high between the events.
//
// Flutter is a steady shake of the pitch at 40 Hz (the pedal: 40.2 Hz at every place; 0.33 hundredths either way at
// 9 o'clock, 1.2 at 12, 2.1 at 3, 2.5 at the most), with a restless part beside it, noise below 25 Hz at four tenths
// of that size, and a jolt of the pitch about three times a second, mostly down. The loudness stands
// still, as the pedal's does with its model off.
//
// Failure is five things, the same in every machine (the pedal's does not change with its model: six of them were
// measured). It has two switches, named after two of the pedal's, and sorted as the owner hears them: the drops'
// takes the drops out, the moments of silence, and nothing else; the snags' takes out all that crackles and
// crumbles: the crackle, the pops, the crinkles and the snags. With both, failure does nothing. This is not the
// pedal's way: with its drops and snags bypassed it still crinkles as often (the first session's last two takes:
// the long and deep drops go, the short dips stay). What is said of the pedal's 12 o'clock here is `failure` 90,
// and its most is 100:
//   crackle   ticks of a frame to a few, added to what goes onto the tape, so they are heard with no sound going
//             in, as hiss is, and take the machine's colour: 3 a second at 10, 6 at 20, 22 at 50, 130 at the most,
//             most of them 45 dB and more under full scale, one now and then 31. Not measured on the pedal, whose
//             failure is heard with nothing going in too: the owner's ear, and this code's guess
//   crinkles  the tape leaves the head for 3 to 8 ms and the highs go first: both low passes close, to 4 kHz or so
//             most times, to 2 kHz and less three times in eight, to a few hundred Hz now and then, and open again.
//             Up to 40 times a second from the pedal's 12 o'clock on. This is what crumbles. Below 12 o'clock the pedal was not measured: here they
//             come in more shallow and less often
//   drops     the tape's sound falls away in about 10 ms, stays away for 25 to 200 ms (to 100 below `failure`
//             50) and is back in 5: silence, or one time in five only 10 dB down. One in three seconds at the
//             pedal's 12 o'clock, close to one a second at the most; below, more than the pedal's knob would give
//             (one in eight seconds at 20), so that their switch is heard there
//   snags     the tape sticks for 19 to 29 ms: the pitch falls by two to four tenths and is back, and the head is
//             5 ms further behind. Often two or three in a row. The pedal has hardly any up to 12 o'clock and one a
//             second at the most. Here they come from the knob's start, small ones first (a snag at 10 is a quarter
//             of a full one, at 80 a whole one): the owner's wish, since a switch for them that is heard only near
//             the top is of little use
//   pops      a thump of 1.5 ms, 60 dB under full scale and now and then 45, with the crinkles: a few a second at 12 o'clock, fifteen at
//             the most
//
// Rules of the audio thread hold here: nothing is allocated, nothing is called, nothing divides by a number that is
// not a power of two, nothing multiplies in 64 bits, no floating point.

#ifndef GENLOSS_CORE_H
#define GENLOSS_CORE_H

typedef unsigned int u32;

enum { TAPE_FRAMES = 64, TAPE_LINE = 4096, TAPE_MASK = TAPE_LINE - 1, TAPE_LIVE = 0x74617065 };
enum { TAPE_UNITY = 65536, TAPE_KNOB_MOST = 100, TAPE_POINTS = 11, TAPE_MODELS = 10 };
// The pedal's echo: 4.05 ms on (179 frames), 13.6 dB under the sound (0.21). What it reads is kept in a ring.
enum { TAPE_ECHO = 256, TAPE_ECHO_MASK = TAPE_ECHO - 1, TAPE_ECHO_BACK = 179, TAPE_ECHO_GAIN = 13763 };
// A machine's edge: none, a low pass of two poles, or a notch.
enum { TAPE_EDGE_NONE = 0, TAPE_EDGE_LOW = 1, TAPE_EDGE_NOTCH = 2, TAPE_EDGE_SHELF = 3 };
// A shelf: the sound less this share of what is under its edge, in 65536ths (the lows 8.6 dB down, the highs left).
enum { TAPE_SHELF = 41091 };

// The knobs: `model` 0 to TAPE_MODELS - 1, the others 0 to 100. `high` 0 and `low` 100 leave the band to the model.
// `drops_off`, when not 0, takes the drops out of what `failure` does, `snags_off` the crackle, the pops, the
// crinkles and the snags. `push`, when it goes from 0 to not 0, is a fault of the tape made by hand, whatever `failure` and its
// switches say (see TAPE_PUSH_RATE); held, more of them follow.
struct TapeKnobs { int wow, flutter, saturate, mix, high, low, failure, model, hiss, drops_off, snags_off, push; };

// What one side keeps between frames. rumble: 28 bits to full scale, rumble2: 27.
struct TapeSide {
    int hold, rumble, rumble2, ring_low, ring_band, edge_low, edge_band, top1, top2;
    u32 seed; int pink[4];
    int echo[TAPE_ECHO];
};

// A machine. Its colour is the pedal's model held against the pedal with its model off, band by band, and this
// chain fitted to it (within 0.2 to 1.1 dB between 30 Hz and 12 kHz).
//   high, high2 its high passes of one pole, as steps in 65536ths (high2 0: only one)
//   ring_f      its resonance: 2 sin(pi f / 44100) in 65536ths
//   ring_q      how narrow: the resonance's own damping is 2^-ring_q (0, 1 or 2)
//   ring        how much of the resonance is added, in 65536ths: the boost is 1 + ring x 2^ring_q
//   edge        its edge: TAPE_EDGE_NONE, TAPE_EDGE_LOW, TAPE_EDGE_NOTCH or TAPE_EDGE_SHELF
//   edge_f      where: 2 sin(pi f / 44100) in 65536ths
//   edge_d      the edge's damping, half of it in 65536ths
//   low1, low2  its low passes of one pole, as steps in 65536ths
//   gain        an eighth of its gain in 65536ths, with what `heat` takes given back. The pedal's models differ in
//               loudness; here a quarter of that is left
//   heat        how much of the drive it takes, in 65536ths
//   grit        how much of the sound goes through the memory at full `saturate`, in 65536ths
//   width       the memory's width, 25 bits to full scale
// The first seven are in the order version 3 saved them by; the eighth came with version 4, the ninth and tenth
// with version 8.
struct TapeModel { int high, high2, ring_f, ring_q, ring, edge, edge_f, edge_d, low1, low2, gain, heat, grit, width; };

static const TapeModel TAPE_MODEL[TAPE_MODELS] = {
    // off: no colour, a plain tape
    {    47,     0,  9329, 0,     0, TAPE_EDGE_NONE,      0, 32768, 65536, 65536,  8192, 65536, 22938, 201327 },
    // vhs, the pedal's model 1: level to 1.5 kHz, then steeply down (-10 dB at 3 kHz, -21 at 5, -35 at 8)
    {    98,     0, 14641, 0, 62259, TAPE_EDGE_LOW,   30527, 32103,  8172, 27387, 10963, 55706, 29491, 335544 },
    // porta (cassette before version 6, tape in 6 and 7), model 4, the pedal's Portamax-RT: the lows 5 dB down, a bump at 200 Hz, the middle 5 dB under it, the highs falling slowly
    {   223,     0,  1920, 0, 56164, TAPE_EDGE_NONE,      0, 32768, 38227, 38017,  6176, 65536, 22938, 201327 },
    // slow, model 5, a cassette at half speed: down from 1 kHz (-10 dB at 1.6 kHz, -22 at 3.2). The page's clicks
    // leave it out since version 5, and off since version 6; they are here for the sounds kept with them
    {    47,     0,  7347, 0, 53064, TAPE_EDGE_LOW,   38574, 41936,  6278, 10007, 10227, 65536, 32768, 402653 },
    // dict (memo before version 8), model 7, the pedal's Dictatron-EX, a dictating machine: no lows (-18 dB at 500 Hz, -44 at 127), a peak at 3 kHz
    { 22099, 20428, 22557, 0, 62259, TAPE_EDGE_NONE,      0, 32768, 28187, 29354, 43169, 58982, 39322, 603980 },
    // toy, model 9: a peak at 1 kHz, a notch at 2.5 kHz (-18 dB), thin above and below
    { 11895,     0,  6744, 0, 26418, TAPE_EDGE_NOTCH, 18750, 31048, 25225, 24478, 22129, 65536, 45875, 838861 },
    // reel, model 12: a little up at 1 kHz, the highs falling slowly (-8 dB at 8 kHz)
    {    47,     0, 11633, 0, 47153, TAPE_EDGE_NONE,      0, 32768, 37637, 36438,  9333, 49152, 19661, 134218 },
    // vhs 3, model 3, the darkest: full lows, down from 400 Hz (-13 dB at 800 Hz, -26 at 1.3 kHz)
    {    47,     0,  2228, 1, 18088, TAPE_EDGE_LOW,    5951, 43192,  3185,  4240, 17167, 55706, 29491, 335544 },
    // cam, model 6, the pedal's CAM-8, a camcorder: the lows 3 dB down, a peak at 2.5 kHz, -5 dB at 8 kHz
    {   138,     0, 22210, 1, 62259, TAPE_EDGE_NONE,      0, 32768, 46472, 47573,  7008, 55706, 29491, 335544 },
    // cassette, model 11, the pedal's AMU-2: thin and bright, a shelf: everything under 2 kHz 8 dB down, a dip
    // before the step, 5 dB up from 5 to 8 kHz
    {    47,     0, 47736, 0, 62259, TAPE_EDGE_SHELF, 27401, 26752, 57836, 60608, 10243, 65536, 22938, 201327 },
};

// What one instance keeps. All zero is "not started": tape_block starts it.
struct Tape {
    u32 live;                     // TAPE_LIVE once started
    u32 snap;                     // 1 until the first block has set every smoothed value to its goal
    u32 clearing;                 // blocks still to spend on clearing the lines: the sound goes by meanwhile
    u32 at;                       // where the lines are written next
    u32 noise;                    // the random numbers' word, never 0
    int wow, flutter;             // the depths as they are now: wow's way a block at an event's peak, flutter's swing
    u32 wow_rest;                 // blocks until wow's next event
    u32 wow_rate, wow_at;         // an event: its step a block (0: none) and where it is, of 2^24
    u32 wow_skew; int wow_down;   // which of the eight shapes, and whether the pitch goes down
    int wow_size, wow_dull;       // how much of the full depth, and how far the highs close with it: 65536ths
    int pos;                      // where wow, the restless part and the snags have left the head, frames x 65536
    u32 flutter_at;               // where in its turn flutter's shake is, of 2^32
    int flutter_pre, flutter_noise;   // the restless part: noise, smoothed twice, 65536 to its usual most
    int ramp, delay;              // how far behind the head reads, frames x 65536: the straight line, and smoothed
    int drive, makeup, share;     // the gain into the tape / 16, what is taken off again / 2, the memory's share: 65536ths
    int hiss;                     // the hiss's gain, 65536ths
    int high, high2, ring_f, ring, edge_f, edge_d, low1, low2, gain;   // the colour, as the model has it
    int level, mix;               // the level and the mix as the last block left them, 0 to 65536
    u32 drop_left; int drop_goal, drop_gain;     // a drop: blocks left, how far down, and where the loudness is
    u32 snag_left, snag_length, snag_again; int snag_step;   // a snag: blocks left and in all, blocks to the next of a row, the rise a block
    u32 dive_hold; int dive_goal, dive;          // a crinkle: blocks until it opens again, how far the low passes close, where they are
    // A fault made by hand: the knob was down at the last block; the kind of the last one; blocks until the next
    // while it is held; the bend's part (0 none, 1 the fall, 2 the rise), where in it (of 2^24), each part's step a
    // block and the head's way a block at its peak; and the blocks the scratch still lasts.
    u32 push_on, push_kind, push_again, push_part, push_at, push_fall_rate, push_rise_rate;
    int push_fall, push_rise;
    u32 push_scratch;
    TapeSide side[2];
    int line[2][2 * TAPE_LINE];   // what the tape holds, 24 bits to full scale, each frame twice
};

// The knobs' tables, at 0, 10, .. 100.
// `saturate`: the gain g = 0.5 x 16^(saturate / 100) up to 60 (2.6), and from there more with every step, to twice
// that at the most: 3.6, 5.5, 9 and 16. As g / 16 in 65536ths ...
static const int TAPE_DRIVE[TAPE_POINTS] = { 2048, 2702, 3566, 4705, 6208, 8192, 10809, 14895, 22381, 36675, 65536 };
// ... and what is taken off again: 1 / g up to g = 1, g^-0.7 above, and of what is added from 60 on only the square
// root (a tape held at its most gets no louder), as half of it in 65536ths.
static const int TAPE_MAKEUP[TAPE_POINTS] = { 65536, 49667, 37641, 29738, 24492, 20171, 16613, 13389, 10333, 7637, 5405 };
// `hiss`: its gain in 65536ths, for the pink noise tape_run makes (16.1 dB under full scale): 66 dB under full scale
// at 10, 4 dB more with every 10, 30 dB under at the most. The pedal's, its noise on, is 58.8 dB under: `hiss` 28.
static const int TAPE_HISS[TAPE_POINTS] = { 0, 208, 332, 526, 833, 1319, 2092, 3316, 5253, 8328, 13198 };
// `high`: a high pass at 5, 20, 40, 70, 110, 170, 260, 400, 600, 800, 1000 Hz, 1 - exp(-2 pi f / 44100) in 65536ths.
static const int TAPE_HIGH[TAPE_POINTS] = { 47, 186, 372, 650, 1019, 1568, 2383, 3630, 5370, 7060, 8703 };
// `low`: low passes at 0.4, 0.6, 0.9, 1.3, 1.9, 2.8, 4, 5.7, 8.2, 12 kHz, and open.
static const int TAPE_LOW[TAPE_POINTS] = { 3630, 5370, 7887, 11081, 15542, 21559, 28470, 36443, 45161, 53679, 65536 };

// `wow`: an event's depth, as the head's way a block at the event's peak in frames x 65536 (41,943 is a pitch of one
// hundredth): 0, 0.13, 0.53, 1.2, 2.1, 3, 3.9, 4.7, 6.8, 8.7 and 10.2 hundredths down at the most (an event takes
// 0.955 to 0.985 of it), half of each up ...
static const int TAPE_WOW_DEEP[TAPE_POINTS] = { 0, 5487, 22033, 50545, 87698, 124851, 161573, 198726, 285129, 366347, 427693 };
// ... and the usual rest between two events, in blocks: 0.48 s down to 0.11 s.
static const int TAPE_WOW_GAP[TAPE_POINTS] = { 334, 288, 242, 197, 174, 151, 128, 105, 94, 84, 76 };
// The eight shapes of an event: where its peak is (0.2 to 0.8 of its length, of 2^24), and 4096 over that and over
// the rest, to measure the way to the peak without dividing.
static const u32 TAPE_WOW_PEAK[8] = { 3355443u, 5033165u, 6710886u, 7549747u, 9227469u, 10066330u, 11744051u, 13421773u };
static const u32 TAPE_WOW_RISE[8] = { 20480u, 13653u, 10240u, 9102u, 7447u, 6827u, 5851u, 5120u };
static const u32 TAPE_WOW_FALL[8] = { 5120u, 5851u, 6827u, 7447u, 9102u, 10240u, 13653u, 20480u };
// The longest event's step a block: 2^24 / 397 blocks (0.58 s). An event is up to eight times as short.
enum { TAPE_WOW_SLOWEST = 42238 };
// `flutter`: the shake's swing either way, frames x 65536 (114,426 is a pitch of one hundredth at 40.2 Hz): 0, 0.05,
// 0.19, 0.37, 0.58, 0.78, 0.99, 1.19, 1.68, 2.13 and 2.45 hundredths.
static const int TAPE_FLUTTER_DEEP[TAPE_POINTS] = { 0, 6522, 21398, 42338, 66024, 89252, 112824, 136167, 192236, 243727, 280344 };
// The shake's step a block: 40.2 Hz of 689.06 blocks a second, of 2^32. The restless part's size, for noise at
// its usual most: 1.4 of the swing a block. A jolt's chance a block: three a second.
enum { TAPE_FLUTTER_STEP = 250570000, TAPE_FLUTTER_NOISE = 47000, TAPE_FLUTTER_JOLT = 73000 };
// `failure`: each kind's chance a block, of 2^24 (24,348 is once a second).
// The knob is laid out so that its first half is a tape that fails a little: 50 is a fifth of the way to the pedal's
// 12 o'clock as version 2 had it, 70 a third, 90 the pedal's 12 o'clock, 100 its most.
// Crinkles: 0, 3, 7, 11, 15, 19, 23, 28, 32, 36 and 40 a second, and how deep they may go, 65536ths.
static const int TAPE_CRINKLE_CHANCE[TAPE_POINTS] = { 0, 81420, 162840, 271400, 369500, 467600, 565670, 671480, 786800, 879200, 968800 };
static const int TAPE_CRINKLE_DEEP[TAPE_POINTS] = { 0, 4227, 8454, 14090, 21234, 28377, 38332, 51131, 65536, 65536, 65536 };
// Drops: 0.07, 0.125, 0.17, 0.21, 0.25, 0.29, 0.33, 0.38, 0.43 and 1.15 a second.
static const int TAPE_DROP_CHANCE[TAPE_POINTS] = { 0, 1704, 3044, 4139, 5113, 6087, 7061, 8035, 9252, 10494, 28000 };
// Snags, the first of a row: 0.08, 0.16, 0.24, 0.31, 0.38, 0.44, 0.49, 0.53, 0.57 and 0.6 a second (the pedal's are
// 0.04 at 90 and 0.6 at 100) ...
static const int TAPE_SNAG_CHANCE[TAPE_POINTS] = { 0, 1948, 3896, 5844, 7548, 9252, 10713, 11931, 12904, 13878, 14609 };
// ... and how much of a full snag one is, 65536ths: a quarter at 10, a whole one from 80 on.
static const int TAPE_SNAG_DEEP[TAPE_POINTS] = { 0, 16384, 22938, 29491, 36045, 42598, 49152, 57344, 65536, 65536, 65536 };
// Pops: 0.02, 0.05, 0.08, 0.2, 0.3, 0.6, 1, 1.9, 3.7 and 15 a second.
static const int TAPE_POP_CHANCE[TAPE_POINTS] = { 0, 559, 1118, 1863, 4656, 7450, 13944, 24616, 46550, 91305, 365220 };
// A fault made by hand (the knob pushed). Each is a bend of the pitch, a scratch, or both, and no two are alike:
//   a bend     the pitch falls and then rises above where it was until the head is back where it stood, so nothing
//              of it is left afterwards. It cannot rise first: the head reads right behind what is written, and what
//              is not yet written cannot be read. Three kinds, each a parabola down and one up:
//                a dip    down by 6 to 14 hundredths in 46 to 139 ms, back up two or four times as slowly: heard
//                         as a dip
//                a snag   down by 18 to 32 hundredths in 23 to 35 ms, back up two or four times as slowly: a jerk
//                a chirp  down by 3 to 6 hundredths in 46 to 139 ms, then up twice or four times as far in half
//                         or a quarter of the time (12 to 70 ms): heard as the pitch jumping up
//   a scratch  35 to 127 ms in which the loudness jumps about between nothing and a half, block by block, the
//              highs close again and again as in a crinkle, and it pops, the first pop 49 dB under full scale
// Of eight pushes two are dips, two snags, three chirps, one a scratch alone; a scratch goes with three of the
// bends. The same kind does not come twice in a row.
// A bend's step a block, of 2^24: falls of 32, 48, 64, 96 blocks (a dip and a chirp), 16, 16, 24, 24 (a snag); the head's way a block at the fall's peak, least and what a draw of 0 to 1023 adds at most.
enum { TAPE_PUSH_DIP = 0, TAPE_PUSH_SNAG = 1, TAPE_PUSH_CHIRP = 2, TAPE_PUSH_BENDS = 3 };
static const u32 TAPE_PUSH_RATE[TAPE_PUSH_BENDS][4] = {
    { 524288u, 349525u, 262144u, 174763u }, { 1048576u, 1048576u, 699051u, 699051u }, { 524288u, 349525u, 262144u, 174763u } };
static const int TAPE_PUSH_LEAST[TAPE_PUSH_BENDS] = { 251658, 754974, 125829 };
static const int TAPE_PUSH_MORE[TAPE_PUSH_BENDS] = { 328, 574, 123 };
// The kinds of eight pushes: the bend (TAPE_PUSH_BENDS for none), and whether it scratches.
static const unsigned char TAPE_PUSH_BEND[8] = { TAPE_PUSH_DIP, TAPE_PUSH_DIP, TAPE_PUSH_SNAG, TAPE_PUSH_SNAG, TAPE_PUSH_CHIRP, TAPE_PUSH_CHIRP, TAPE_PUSH_CHIRP, TAPE_PUSH_BENDS };
static const unsigned char TAPE_PUSH_SCRATCH[8] = { 0, 1, 0, 1, 0, 1, 0, 1 };
// The crackle: a tick's chance a block (3, 6, 10, 15, 22, 32, 45, 65, 90 and 130 a second), and how loud the ticks
// are, 65536ths of their most: a half at 10.
static const int TAPE_TICK_CHANCE[TAPE_POINTS] = { 0, 73044, 146088, 243480, 365220, 535656, 779136, 1095660, 1582620, 2191320, 3165240 };
static const int TAPE_TICK_GAIN[TAPE_POINTS] = { 0, 32768, 36045, 39322, 42598, 45875, 49152, 52429, 56361, 60948, 65536 };
// The nearest the head reads, one frame behind what was just written, and the furthest: the three frames the curve
// reads around it stay inside the line. A snag needs this much room to the furthest.
enum { TAPE_NEAREST = 1 << 16, TAPE_FAR = (TAPE_LINE - 8) << 16, TAPE_SNAG_ROOM = 400 << 16 };
static_assert((TAPE_FAR >> 16) + 4 < TAPE_LINE, "the line holds the furthest the head reads");
// Where the sound into the tape is held, 25 bits to full scale: 1.55, so that with the memory's width (0.05 at
// most) it stays below 1.633, the square root of 8 / 3, where the tape's curve is level.
enum { TAPE_IN_MOST = 52009369, TAPE_WIDTH_MOST = 1677721 };

#define TAPE_INLINE static inline __attribute__((always_inline))

// x times g / 65536 for g from 0 to 65536, rounded down: two products of 32 bits, nothing wider.
TAPE_INLINE int tape_times(int x, int g) {
    return (x >> 16) * g + (int)((((u32)x & 0xffffu) * (u32)g) >> 16);
}

TAPE_INLINE int tape_held(int v, int least, int most) {
    return v < least ? least : v > most ? most : v;
}

// A knob of 0 to 100 as 0 to 65536 (671,089 / 1024 is 655.36 and a hair).
TAPE_INLINE u32 tape_gain(int knob) {
    return ((u32)tape_held(knob, 0, TAPE_KNOB_MOST) * 671089u) >> 10;
}

// g x g for g of 0 to 65536, in 65536ths.
TAPE_INLINE int tape_squared(u32 g) {
    return (int)(((g >> 1) * (g >> 1)) >> 14);
}

// A table of eleven points read at a knob of 0 to 100, straight between the points.
TAPE_INLINE int tape_along(const int* table, int knob) {
    u32 k = (u32)tape_held(knob, 0, TAPE_KNOB_MOST);
    u32 point = (k * 6554u) >> 16;                        // k / 10
    if (point >= (u32)(TAPE_POINTS - 1)) return table[TAPE_POINTS - 1];
    u32 rest = k - point * 10u;                           // 0 to 9
    return table[point] + (((table[point + 1] - table[point]) * (int)(rest * 205u)) >> 11);   // 205 / 2048 is a tenth
}

// One step of a value toward its goal, a 2^shift-th of the way; the last small step lands on the goal.
TAPE_INLINE int tape_toward(int now, int goal, int shift) {
    int step = (goal - now) >> shift;
    return step == 0 ? goal : now + step;
}

TAPE_INLINE u32 tape_random(Tape* t) {
    u32 n = t->noise;
    n ^= n << 13;
    n ^= n >> 17;
    n ^= n << 5;
    t->noise = n;
    return n;
}

// x times g / 65536 for g from -65536 to 65536.
TAPE_INLINE int tape_signed(int x, int g) {
    return g < 0 ? -tape_times(x, -g) : tape_times(x, g);
}

// Starts an instance anew: everything but the lines forgotten at once, the lines cleared over the next blocks
// (TAPE_CLEARING of them, a part each), so that no block costs more than a block of sound does.
enum { TAPE_CLEARING = 4, TAPE_HEAD_WORDS = (sizeof(Tape) - sizeof(((Tape*)0)->line)) >> 2,
       TAPE_PART_WORDS = (sizeof(((Tape*)0)->line) >> 2) / TAPE_CLEARING };
static inline void tape_start(Tape* t) {
    u32* word = (u32*)t;
    for (u32 i = 0; i < (u32)TAPE_HEAD_WORDS; ++i) word[i] = 0;
    t->live = TAPE_LIVE;
    t->snap = 1;
    t->clearing = TAPE_CLEARING;
    t->noise = 0x2545f491u;
    t->drop_goal = t->drop_gain = TAPE_UNITY;
    t->dive_goal = t->dive = TAPE_UNITY;
    t->wow_rest = 100u;
    t->side[0].seed = 0x1234567u;                          // each side its own hiss
    t->side[1].seed = 0x9e3779b9u;
}

// What a block has worked out for its frames: the same for both sides.
struct TapeNow {
    int drive, width, share;                              // into the tape, and its memory
    int high, high2, ring_f, ring_q, ring;                // the colour
    int edge, edge_f, edge_d, low1, low2, gain;
    int hiss;                                             // the hiss's gain, 65536ths
    int pop;                                              // a thump, added for the block: 24 bits to full scale
    int tick; u32 tick_at, tick_frames;                   // the crackle's tick: its size, the frame it begins at, how many it lasts
    int ramp, delay, ramp_step;                           // where the head reads as the block begins, and the line's step
    int level, level_step;                                // the level in 64ths of a 65536th, and its step a frame
    int mix, mix_step;                                    // the mix, the same way
    u32 at, frames;
    bool heard;                                           // at mix 0 the buffer is not written: the sound as it came
};

// One block of one side, `sound` Q1.31 and changed in place. Each side is run on its own, start to end, so that
// what a side keeps between frames stays in the processor's registers; both sides work out the same distances.
// `end` gets the distances as the block ends.
TAPE_INLINE void tape_run(TapeSide* side, int* line, int* sound, const TapeNow* now, int* end) {
    int hold = side->hold, rumble = side->rumble, rumble2 = side->rumble2, ring_low = side->ring_low, ring_band = side->ring_band;
    int edge_low = side->edge_low, edge_band = side->edge_band, top1 = side->top1, top2 = side->top2;
    int pink0 = side->pink[0], pink1 = side->pink[1], pink2 = side->pink[2], pink3 = side->pink[3];
    int* const echo = side->echo;
    u32 seed = side->seed;
    const int hiss = now->hiss;
    const int drive = now->drive, width = now->width, share = now->share;
    const int high = now->high, high2 = now->high2, ring_f = now->ring_f, ring_q = now->ring_q, ring = now->ring;
    const int edge = now->edge, edge_f = now->edge_f, edge_d = now->edge_d, low1 = now->low1, low2 = now->low2, gain = now->gain;
    const int tick = now->tick; const u32 tick_at = now->tick_at, tick_frames = now->tick_frames;
    const int pop = now->pop, ramp_step = now->ramp_step, level_step = now->level_step, mix_step = now->mix_step;
    int ramp = now->ramp, delay = now->delay, level = now->level, mix = now->mix;
    u32 at = now->at;
    const u32 frames = now->frames;
    const bool heard = now->heard;
    for (u32 i = 0; i < frames; ++i) {
        // Where the head reads: the frame `back` behind the one written now (1 at least), and `between` (1 to 65536)
        // of the way to it from the frame before.
        ramp += ramp_step;
        delay += (ramp - delay) >> 4;
        u32 back = (u32)delay >> 16;
        int between = 65536 - (int)((u32)delay & 0xffffu);
        level += level_step;
        mix += mix_step;
        int in = sound[i];
        // Into the tape, 25 bits to full scale; the memory holds a part of it back.
        int u = tape_held(tape_times(in >> 2, drive), -TAPE_IN_MOST, TAPE_IN_MOST);
        int least = u - width, most = u + width;
        hold = hold < least ? least : hold > most ? most : hold;
        int m = u + tape_times(hold - u, share);
        int h = m >> 11;                                  // 14 bits to full scale
        int cube = (((h * h) >> 14) * h) >> 14;
        int y = m - cube * 256;                           // x - x^3 / 8
        // The level, the pop and the crackle's tick: 24 bits to full scale.
        int v = tape_times(y, level >> 6) + pop;
        if (i - tick_at < tick_frames) v += tick;
        // The hiss: noise of 23 bits, and four low passes of it (at 4.9 kHz, 940, 220 and 27 Hz) added in such
        // shares that the sum is the pedal's hiss, band by band: between white and pink, 1.5 dB less an octave down
        // to 100 Hz, more again below 60.
        if (hiss) {
            seed = seed * 1664525u + 1013904223u;
            int n = (int)seed >> 8;
            pink0 += (n - pink0) >> 1;
            pink1 += (n - pink1) >> 3;
            pink2 += (n - pink2) >> 5;
            pink3 += (n - pink3) >> 8;
            v += tape_times((n >> 2) + (pink0 >> 2) + (pink1 >> 1) + (pink2 >> 3) + pink3 * 4, hiss);
        }
        // The pedal's echo, on the way onto the tape: where the comb's peaks are does not move with the pitch.
        echo[at & (u32)TAPE_ECHO_MASK] = v;
        v += tape_times(echo[(at - (u32)TAPE_ECHO_BACK) & (u32)TAPE_ECHO_MASK], TAPE_ECHO_GAIN);
        line[at] = v;
        line[at + (u32)TAPE_LINE] = v;
        // The head: a curve through the four frames around where it reads.
        const int* four = &line[(at - back - 2u) & (u32)TAPE_MASK];
        int x0 = four[0], x1 = four[1], x2 = four[2], x3 = four[3];
        int c1 = (x2 - x0) >> 1;
        int c2 = x0 - x1 - x1 - (x1 >> 1) + x2 + x2 - (x3 >> 1);
        int c3 = ((x3 - x0) >> 1) + (x1 - x2) + ((x1 - x2) >> 1);
        int read = x1 + tape_times(c1 + tape_times(c2 + tape_times(c3, between), between), between);
        // The colour: the high passes, the resonance added, the edge, the two low passes.
        rumble += tape_times(read * 16 - rumble, high);   // kept sixteen times finer, so that it settles on the sound
        int a = read - (rumble >> 4);
        if (high2) {
            rumble2 += tape_times(a * 8 - rumble2, high2);
            a -= rumble2 >> 3;
        }
        ring_low += tape_times(ring_band, ring_f);
        ring_band += tape_times(a - ring_low - (ring_band >> ring_q), ring_f);
        int b = a + tape_times(ring_band, ring);
        if (edge) {
            edge_low += tape_times(edge_band, edge_f);
            edge_band += tape_times(b - edge_low - tape_times(edge_band, edge_d) * 2, edge_f);
            int damped = tape_times(edge_band, edge_d) * 2;
            b = edge == TAPE_EDGE_LOW ? edge_low : edge == TAPE_EDGE_NOTCH ? b - damped : b - tape_times(edge_low + damped, TAPE_SHELF);
        }
        top1 += tape_times(b - top1, low1);
        top2 += tape_times(top1 - top2, low2);
        at = (at + 1u) & (u32)TAPE_MASK;
        if (heard) {
            int dry = in >> 7;
            int tape = tape_times(tape_held(top2, -(1 << 27), (1 << 27) - 1) * 8, gain);
            int out = tape_held(dry + tape_times(tape_held(tape, -(1 << 26), 1 << 26) - dry, mix >> 6), -(1 << 24), (1 << 24) - 1);
            sound[i] = (int)((u32)out << 7);
        }
    }
    side->hold = hold;
    side->rumble = rumble;
    side->rumble2 = rumble2;
    side->ring_low = ring_low;
    side->ring_band = ring_band;
    side->edge_low = edge_low;
    side->edge_band = edge_band;
    side->top1 = top1;
    side->top2 = top2;
    side->seed = seed;
    side->pink[0] = pink0;
    side->pink[1] = pink1;
    side->pink[2] = pink2;
    side->pink[3] = pink3;
    end[0] = ramp;
    end[1] = delay;
}

// One block: `left` and `right` are Q1.31 and changed in place, `frames` at most 64. Not started, it starts:
// the first TAPE_CLEARING blocks then pass the sound as it came.
static inline void tape_block(Tape* t, int* left, int* right, u32 frames, const TapeKnobs* knobs) {
    if (t->live != (u32)TAPE_LIVE) tape_start(t);
    if (t->clearing) {                                    // starting: a part of the lines cleared, the sound as it came
        u32* word = (u32*)t->line + (--t->clearing) * (u32)TAPE_PART_WORDS;
        for (u32 i = 0; i < (u32)TAPE_PART_WORDS; ++i) word[i] = 0;
        return;
    }
    if (frames > (u32)TAPE_FRAMES) frames = TAPE_FRAMES;
    u32 snap = t->snap;
    t->snap = 0;

    // The knobs' goals, and each value a step toward its goal.
    const TapeModel* model = &TAPE_MODEL[tape_held(knobs->model, 0, TAPE_MODELS - 1)];
    int hot = tape_squared(tape_gain(knobs->saturate));
    int wow_goal = tape_along(TAPE_WOW_DEEP, knobs->wow);
    int flutter_goal = tape_along(TAPE_FLUTTER_DEEP, knobs->flutter);
    int drive_goal = tape_times(tape_along(TAPE_DRIVE, knobs->saturate), model->heat);
    int makeup_goal = tape_along(TAPE_MAKEUP, knobs->saturate);
    int share_goal = tape_times(hot, model->grit);       // none at 0: the tape's curve alone
    int high_goal = tape_along(TAPE_HIGH, knobs->high), low_goal = tape_along(TAPE_LOW, knobs->low);
    if (high_goal < model->high) high_goal = model->high; // the owner's filters narrow the machine's band
    int low1_goal = low_goal < model->low1 ? low_goal : model->low1, low2_goal = low_goal < model->low2 ? low_goal : model->low2;
    int hiss_goal = tape_along(TAPE_HISS, knobs->hiss);
    int mix_goal = (int)tape_gain(knobs->mix);
    int mix_was = snap ? mix_goal : t->mix;
    t->wow = snap ? wow_goal : tape_toward(t->wow, wow_goal, 5);
    t->flutter = snap ? flutter_goal : tape_toward(t->flutter, flutter_goal, 5);
    t->drive = snap ? drive_goal : tape_toward(t->drive, drive_goal, 3);
    t->makeup = snap ? makeup_goal : tape_toward(t->makeup, makeup_goal, 3);
    t->share = snap ? share_goal : tape_toward(t->share, share_goal, 3);
    t->high = snap ? high_goal : tape_toward(t->high, high_goal, 3);
    t->high2 = snap ? model->high2 : tape_toward(t->high2, model->high2, 3);
    t->low1 = snap ? low1_goal : tape_toward(t->low1, low1_goal, 3);
    t->low2 = snap ? low2_goal : tape_toward(t->low2, low2_goal, 3);
    t->ring_f = snap ? model->ring_f : tape_toward(t->ring_f, model->ring_f, 3);
    t->ring = snap ? model->ring : tape_toward(t->ring, model->ring, 3);
    t->gain = snap ? model->gain : tape_toward(t->gain, model->gain, 3);
    if (model->edge) {                                    // an edge that begins is where it is to be at once
        bool begins = snap || t->edge_f == 0;
        t->edge_f = begins ? model->edge_f : tape_toward(t->edge_f, model->edge_f, 3);
        t->edge_d = begins ? model->edge_d : tape_toward(t->edge_d, model->edge_d, 3);
    } else if (t->edge_f) {                               // and one that ends forgets what it held
        t->edge_f = 0;
        t->side[0].edge_low = t->side[0].edge_band = t->side[1].edge_low = t->side[1].edge_band = 0;
    }
    if (t->high2 == 0) t->side[0].rumble2 = t->side[1].rumble2 = 0;
    t->mix = snap ? mix_goal : tape_toward(t->mix, mix_goal, 3);
    t->hiss = snap ? hiss_goal : tape_toward(t->hiss, hiss_goal, 3);

    // Wow: an event, or the rest between two. `way` is how far the head moves this block, further behind for a
    // pitch that goes down; `dull` how far the highs close with it.
    int way = 0, dull = 0;
    if (t->wow_rest) {
        --t->wow_rest;
    } else {
        if (!t->wow_rate) {                                                  // an event begins
            u32 r = tape_random(t);
            u32 octave = r & 3u;
            if (octave == 3u) octave = 1u;
            t->wow_rate = (((u32)TAPE_WOW_SLOWEST * (1024u + ((r >> 2) & 1023u))) >> 10) << octave;
            t->wow_at = 0;
            t->wow_skew = (r >> 12) & 7u;
            t->wow_size = 62587 + (int)((r >> 15) & 2047u);                  // 0.955 to 0.985 of the full depth
            t->wow_dull = 22938 + (int)((r >> 20) & 255u) * 167;             // 0.35 to 1
            t->wow_down = (int)((r >> 28) & 1u);
            // The head needs room: near the line's start the pitch cannot rise, near its end it cannot fall.
            if (t->ramp - TAPE_NEAREST < t->wow * 48) t->wow_down = 1;
            else if (TAPE_FAR - t->ramp < t->wow * 210) t->wow_down = 0;
        }
        t->wow_at += t->wow_rate;
        if (t->wow_at >= (1u << 24)) {                                       // over: a rest of 0.4 to 1.9 of the usual
            u32 m = tape_random(t) & 1023u;
            t->wow_rate = 0;
            t->wow_rest = ((u32)tape_along(TAPE_WOW_GAP, knobs->wow) * (410u + m + (m >> 1))) >> 10;
        } else {
            // x, the way to the peak as a part of the rise or of the fall; the shape is (1 - x^2)(1 - x^2 / 4)
            // down and (1 - x^2)(1 + x^2 / 4) up: the pedal's dips are a little slimmer than its rises.
            u32 peak = TAPE_WOW_PEAK[t->wow_skew];
            u32 x = t->wow_at < peak ? (((peak - t->wow_at) >> 8) * TAPE_WOW_RISE[t->wow_skew]) >> 12
                                     : (((t->wow_at - peak) >> 8) * TAPE_WOW_FALL[t->wow_skew]) >> 12;
            if (x > 65535u) x = 65535u;
            int x2 = (int)((x * x) >> 16);
            int shape = 65536 - x2;
            int quarter = tape_times(shape, x2 >> 2);
            shape = t->wow_down ? shape - quarter : shape + quarter;
            int size = tape_times(t->wow, t->wow_size);
            way = t->wow_down ? tape_times(size, shape) : -tape_times(size >> 1, shape);
            dull = tape_times(shape, t->wow_dull);
        }
    }

    // Flutter: the shake, a sine near enough (a parabola, straightened), -65536 to 65536; and the restless part.
    t->flutter_at += (u32)TAPE_FLUTTER_STEP;
    int turn = (int)(t->flutter_at >> 15) - 65536;
    int bow = tape_times(turn, 65536 - (turn < 0 ? -turn : turn)) * 4;
    int shake = tape_held(bow + tape_times(tape_signed(bow, bow < 0 ? -bow : bow) - bow, 14746), -65536, 65536);
    {
        u32 r = tape_random(t), j = tape_random(t);
        int push = (int)r >> 15;
        if ((j >> 8) < (u32)TAPE_FLUTTER_JOLT) push += (j & 3u) ? 14 << 16 : -(14 << 16);   // a jolt: the pitch down, three times in four
        t->flutter_pre += ((push - t->flutter_pre) * 13) >> 6;              // noise below 25 Hz, twice
        t->flutter_noise += ((t->flutter_pre - t->flutter_noise) * 13) >> 6;
    }
    way += tape_signed(tape_times(t->flutter, TAPE_FLUTTER_NOISE) * 2, tape_held(t->flutter_noise >> 1, -65536, 65536));

    // Failure. A chance is so many in 2^24 a block; what a failure is like comes from a second draw.
    if (t->drop_left) {
        if (--t->drop_left == 0) t->drop_goal = TAPE_UNITY;
    } else if (!knobs->drops_off && (int)(tape_random(t) >> 8) < tape_along(TAPE_DROP_CHANCE, knobs->failure)) {
        u32 q = tape_random(t);
        u32 octave = q & 3u;
        if (octave == 3u) octave = 1u;
        if (octave == 2u && knobs->failure < 50) octave = 0u;                // a tape that fails a little: 100 ms at most
        t->drop_left = (17u + ((((q >> 2) & 63u) * 17u) >> 6)) << octave;     // 25 to 200 ms
        t->drop_goal = (q >> 28) < 3u ? 13107 + (int)((q >> 8) & 8191u) : 0; // three in sixteen: 10 to 14 dB down only
    }
    t->drop_gain = tape_toward(t->drop_gain, t->drop_goal, 1);
    int snag_chance = knobs->snags_off ? 0 : tape_along(TAPE_SNAG_CHANCE, knobs->failure);
    if (t->snag_left) {                                                      // the head's way rises and falls: a peak
        u32 done = t->snag_length - t->snag_left, side = done < t->snag_left ? done : t->snag_left;
        way += (int)(side < 4u ? side : 4u) * t->snag_step;
        --t->snag_left;
    } else {
        bool now_ = false;
        if (snag_chance == 0) t->snag_again = 0;
        if (t->snag_again) now_ = --t->snag_again == 0;
        else now_ = (int)(tape_random(t) >> 8) < snag_chance;
        if (now_ && TAPE_FAR - t->ramp > TAPE_SNAG_ROOM) {
            u32 q = tape_random(t);
            t->snag_length = t->snag_left = 13u + (q & 7u);                  // 19 to 29 ms
            // A full one takes the pitch down by 0.21 to 0.38 at the peak; a small one by its part of that.
            t->snag_step = tape_times((int)(880000u + ((q >> 4) & 1023u) * 690u) >> 2, tape_along(TAPE_SNAG_DEEP, knobs->failure));
            t->snag_again = (q & 0x4000u) ? 20u + ((q >> 16) & 63u) : 0u;    // every other one has another 30 to 120 ms on
        }
    }
    if (t->dive_hold && --t->dive_hold == 0) t->dive_goal = TAPE_UNITY;
    if (!knobs->snags_off && (int)(tape_random(t) >> 8) < tape_along(TAPE_CRINKLE_CHANCE, knobs->failure)) {
        u32 q = tape_random(t);
        // The low passes' step falls to 0.34 to 0.6 of what it was, and three times in eight to 0.02 to 0.34: only
        // these reach down to 1 kHz (less far at a low `failure`).
        int deep = ((q >> 20) & 7u) < 3u ? 64225 - (int)(((q & 0xffffu) * 20644u) >> 16) : 43581 - (int)(((q & 0xffffu) * 17367u) >> 16);
        t->dive_goal = TAPE_UNITY - tape_times(tape_along(TAPE_CRINKLE_DEEP, knobs->failure), deep);
        t->dive_hold = 1u + ((q >> 16) & 3u);
        if (t->dive > t->dive_goal) t->dive = t->dive_goal;                  // closed at once, opened by halves
    }
    t->dive = tape_toward(t->dive, t->dive_goal, 1);
    int pop = 0;
    if (!knobs->snags_off && (int)(tape_random(t) >> 8) < tape_along(TAPE_POP_CHANCE, knobs->failure)) {
        u32 q = tape_random(t);
        pop = 4000 + (int)(q & 4095u);                                       // 66 to 60 dB under full scale,
        if ((q >> 28) == 0u) pop *= 6;                                       // one in sixteen 16 dB more
        if (q & 0x10000u) pop = -pop;
    }
    // The crackle: at most one tick a block, one to four frames long (one in eight four frames longer), its size
    // the product of two draws, so that most are small and a few stand out: 52 to 31 dB under full scale at the most.
    int tick = 0;
    u32 tick_at = 0, tick_frames = 0;
    if (!knobs->snags_off && (int)(tape_random(t) >> 8) < tape_along(TAPE_TICK_CHANCE, knobs->failure)) {
        u32 q = tape_random(t);
        tick = tape_times(20000 + (int)(((q & 1023u) * ((q >> 10) & 1023u)) >> 10) * 220, tape_along(TAPE_TICK_GAIN, knobs->failure));
        if (q & 0x80000000u) tick = -tick;
        tick_frames = 1u + ((q >> 20) & 3u) + (((q >> 22) & 7u) == 0u ? 4u : 0u);
        tick_at = (q >> 25) & 63u;
    }

    // A fault made by hand: one when the knob goes down, and while it is held another 0.15 to 0.5 s after each.
    {
        bool begins = false;
        if (!knobs->push) {
            t->push_on = 0;
        } else if (!t->push_on) {
            t->push_on = 1;
            begins = true;
        } else if (!t->push_part && !t->push_scratch) {
            if (t->push_again) --t->push_again;
            else begins = true;
        }
        if (begins) {
            u32 q = tape_random(t), kind = q & 7u;
            if (kind == t->push_kind) kind = (kind + 3u) & 7u;
            t->push_kind = kind;
            t->push_again = 100u + ((q >> 3) & 255u);
            u32 bend = TAPE_PUSH_BEND[kind];
            t->push_part = 0;
            if (bend < (u32)TAPE_PUSH_BENDS) {
                u32 times = 1u + ((q >> 11) & 1u);                               // the rise: two or four times ...
                t->push_part = 1;
                t->push_at = 0;
                t->push_fall_rate = TAPE_PUSH_RATE[bend][(q >> 12) & 3u];
                t->push_fall = TAPE_PUSH_LEAST[bend] + (int)((q >> 14) & 1023u) * TAPE_PUSH_MORE[bend];
                if (bend == (u32)TAPE_PUSH_CHIRP) {                              // ... as quick and as far,
                    t->push_rise_rate = t->push_fall_rate << times;
                    t->push_rise = t->push_fall << times;
                } else {                                                         // or as slow and as little
                    t->push_rise_rate = t->push_fall_rate >> times;
                    t->push_rise = t->push_fall >> times;
                }
            }
            if (TAPE_PUSH_SCRATCH[kind]) {
                t->push_scratch = 24u + ((q >> 24) & 63u);
                t->drop_left = t->push_scratch;                                  // the loudness is the scratch's for as long
                t->drop_goal = 0;
                pop = (q & 0x80000000u) ? -30000 : 30000;
            }
        }
        if (t->push_part) {                                                      // the bend: 1 - (2x - 1)^2, down and then up
            u32 from_middle = t->push_at >> 7;                                   // of 2^17
            from_middle = from_middle < 65536u ? 65536u - from_middle : from_middle - 65536u;
            if (from_middle > 65535u) from_middle = 65535u;
            int shape = 65536 - (int)((from_middle * from_middle) >> 16);
            if (t->push_part == 1u) {
                way += tape_times(t->push_fall, shape);
                t->push_at += t->push_fall_rate;
            } else {
                way -= tape_times(t->push_rise, shape);
                t->push_at += t->push_rise_rate;
            }
            if (t->push_at >= (1u << 24)) {
                t->push_at = 0;
                t->push_part = t->push_part == 1u ? 2u : 0u;
            }
        }
        if (t->push_scratch) {
            --t->push_scratch;
            u32 q = tape_random(t);
            if (t->drop_left && (q & 1u)) t->drop_goal = (int)((q >> 1) & 32767u);       // nothing to a half
            if (((q >> 16) & 3u) == 0u) {                                                // a crinkle, one block in four
                t->dive_goal = TAPE_UNITY - 21891 - (int)((q >> 18) & 32767u);           // the low passes' step to 0.17 to 0.67
                t->dive_hold = 1u + ((q >> 12) & 3u);
                if (t->dive > t->dive_goal) t->dive = t->dive_goal;
            }
            if (pop == 0 && ((q >> 8) & 7u) == 0u) pop = (q & 0x40000000u) ? -6000 : 6000;   // and a pop, one in eight
        }
    }

    // The level: what the drive added taken off, and the drop.
    int level_goal = tape_times(t->makeup, t->drop_gain);
    int level_was = snap ? level_goal : t->level;
    t->level = level_goal;

    // The low passes: closed by up to four tenths with an event of wow (all of that from the pedal's 12 o'clock
    // on), and by a crinkle.
    int far = tape_held(((t->wow >> 3) * 11) >> 2, 0, TAPE_UNITY);
    int open = tape_times(TAPE_UNITY - tape_times(tape_times(dull, far), 26870), t->dive);

    // How far behind the head reads: what wow, the restless part and the snags have left, coming back slowly; the
    // shake; and room for the restless part to go the other way. Held between the nearest and the furthest.
    t->pos += way;
    t->pos -= t->pos >> 11;
    int goal = TAPE_NEAREST + t->flutter * 33 + tape_signed(t->flutter, shake) + t->pos;
    if (goal < TAPE_NEAREST) { t->pos += TAPE_NEAREST - goal; goal = TAPE_NEAREST; }
    if (goal > TAPE_FAR) { t->pos -= goal - TAPE_FAR; goal = TAPE_FAR; }
    if (snap) t->ramp = t->delay = goal;

    TapeNow now;
    now.drive = t->drive;
    now.width = model->width;
    now.share = t->share;
    now.high = t->high;
    now.ring_f = t->ring_f;
    now.high2 = t->high2;
    now.ring_q = model->ring_q;
    now.ring = t->ring;
    now.edge = model->edge;
    now.edge_f = t->edge_f;
    now.edge_d = t->edge_d;
    now.low1 = tape_times(t->low1, open);
    now.low2 = tape_times(t->low2, open);
    now.gain = t->gain;
    now.hiss = t->hiss;
    now.pop = pop;
    now.tick = tick;
    now.tick_at = tick_at;
    now.tick_frames = tick_frames;
    now.ramp = t->ramp;
    now.delay = t->delay;
    now.ramp_step = (goal - t->ramp) / 64;                // toward 0: the line never goes past its goal
    now.level = level_was << 6;
    now.level_step = level_goal - level_was;
    now.mix = mix_was << 6;
    now.mix_step = t->mix - mix_was;
    now.at = t->at;
    now.frames = frames;
    now.heard = (mix_was | t->mix) != 0;
    int end[2];
    tape_run(&t->side[0], t->line[0], left, &now, end);
    tape_run(&t->side[1], t->line[1], right, &now, end);
    t->at = (t->at + frames) & (u32)TAPE_MASK;
    t->ramp = end[0];
    t->delay = end[1];
}

#endif
