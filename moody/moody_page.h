// moody_page.h: what moody's page shows, painted anew at every frame on the base's blank page, which is black.
//
//   In the four corners, the four knobs, each in its knob's corner and colour (blue top left, ochre bottom left, the
//   third top right, red bottom right): a small heading, and under it the value as a large white number of thin
//   strokes, or, for the three values called SPEED, a gauge: an arc of eleven ticks and a hand. With shift held,
//   the corners are what the knobs turn then: the dirt, the smear, and (as a tape) where the part that plays lies in
//   the loop; the red knob's is as without.
//   In the middle, two discs of lines that lie over each other: the left one is what is played, the right one the
//   loop.
//     The mix pushes them into each other: at 0 they only touch, at 100 they lie on each other; and the louder of
//     the two is the lighter.
//     The clock is how close the lines lie: few and far apart when it is low, many when it is high.
//     As a tape, the two turn against each other like two reels, as fast as the speed and the other way round when
//     it plays backward; the shorter the loop, the smaller its whole disc.
//     Stretched, the lines are level and run against each other, as fast as the stretch's speed, standing at 0; and
//     the grains' length is how far apart the loop's lines lie and how thick they are (the clock a little too).
//     In bursts, the loop's disc is cut into slices, one for each of the loop's sounds, where they begin; a step
//     kicks its slice to the side, and the left disc gives way the other way. A stirred step's slice is red, its
//     lines thick for an octave down and thin for one up. While what is played stirs, the left disc flickers.
//     Masked, the two are as a tape's; while what is played breaks the loop, the loop's lines are thick and
//     white, and the left disc is lit up. (A first picture, not yet looked at with the pack's owner.)
//     Listening, only the left disc is lit, and moves. While the loop is added to, it is red. Off, all is dark.
//   Under the discs, the way of playing; red with a dot while the loop is added to.
//
// Everything is drawn from strokes of the pack's own (moody_art.h, made by moody_art.py); nothing is the unit's.
// Whole numbers only: no division but by this file's own hand, no fraction. Angles are 65536 to a turn (the discs'
// own: all of 32 bits to a turn), places of a stroke 256 to a pixel, a line's place across a disc 65536 to a pixel.
//
// Who takes this file in says before it what the base's paint helpers are (op1f_paint_mask): the pack's source
// through the card's header, a computer's test with stand-ins of its own (tests/moody_look.cpp), so the page can be
// looked at before it goes onto a unit.

#include "moody_art.h"

#define PAGE_RGB(r, g, b) ((((unsigned)(r) & 0xf8u) << 8) | (((unsigned)(g) & 0xfcu) << 3) | (((unsigned)(b) & 0xffu) >> 3))
enum { PAGE_INK, PAGE_BLUE, PAGE_OCHRE, PAGE_WHITE, PAGE_RED, PAGE_DIM, PAGE_SPECK, PAGE_COLOURS };
static const unsigned PAGE_COLOUR[PAGE_COLOURS] = {
    PAGE_RGB(0xe9, 0xed, 0xcf), PAGE_RGB(0x3f, 0xa2, 0xee), PAGE_RGB(0xe9, 0xa5, 0x3a), PAGE_RGB(0xf2, 0xf5, 0xf8),
    PAGE_RGB(0xff, 0x3d, 0x1f), PAGE_RGB(0x4e, 0x54, 0x70), PAGE_RGB(0x9a, 0xa3, 0xc8) };
enum { PAGE_BLACK = 0 };

enum { PAGE_TAPE = 0, PAGE_STRETCH = 1, PAGE_BURST = 2, PAGE_MASK = 3 };
enum { PAGE_OFF = 0, PAGE_LISTENS = 1, PAGE_PLAYS = 2 };
enum { PAGE_SOUNDS = 8 };

// A frame's page.
//   way      PAGE_TAPE, PAGE_STRETCH, PAGE_BURST or PAGE_MASK
//   does     PAGE_OFF, PAGE_LISTENS or PAGE_PLAYS
//   adds     not 0 while the loop is added to
//   mix, length, grain, pace, sense   0 to 100
//   clock    0 to 10
//   speed    0 to 7: the tape's, back at 4, 2, 1 and a half times, on at a half, 1, 2 and 4 times
//   amount   -50 to 50: the stretch's
//   sounds   in bursts, how many sounds the loop has, 1 to 8; `cut`: where each begins, in 65536ths of the part played
//   beats    the steps begun so far, going round; `sound`: the sound of the step that plays; `stir`: 0 for a step as
//            the pattern has it, else what it was stirred to: 1 an octave down, 2 as it is, 3 a fifth up, 4 an octave up
//   stirs    not 0 while what is played is loud enough to stir the pattern
//   name     not 0: the way's name is written under the discs
//   place    where the part that plays lies in the loop, 0 to 100
//   depth    0 to 100: the mask's variance, 50 its middle
//   dirt, smear   0 to 100
//   shift    not 0 while shift is held
//   mask     0 to 256: how hard what is played breaks a masked loop now
//   ms       the frame's clock
//   sync     in time with the unit's tempo: then the tape's corner is headed SYNC and says how long a time through
//            lasts, `division` (0 to 14: a place in PAGE_PART, parts of a bar) over the tape's speed, a burst's step as `step_note` and the grains' note as `grain_note` (0 to 7)
struct PageLook { int way, does, adds, mix, clock, length, speed, grain, amount, pace, sense, sounds; unsigned cut[PAGE_SOUNDS], beats;
                  int sound, stir, stirs, name, place, depth, dirt, smear, shift, mask; unsigned ms;
                  int sync, division, step_note, grain_note; };

enum { PAGE_LEFT = 0, PAGE_RIGHT = 1, PAGE_MIDDLE = 2 };
// Where things are, as on genloss's page: the headings and the numbers 15 pixels from the sides.
enum { PAGE_X_LEFT = 16, PAGE_X_RIGHT = 464, PAGE_HEAD_TOP = 10, PAGE_NUMBER_TOP = 31, PAGE_HEAD_BOTTOM = 153, PAGE_NUMBER_BOTTOM = 174,
       PAGE_NAME_X = 240, PAGE_NAME_Y = 203, PAGE_GAUGE_DOWN = 34, PAGE_BIG_DOWN = 20 };
enum { PAGE_DIGIT_ADVANCE = 34, PAGE_ONE_ADVANCE = 8, PAGE_ONE_WIDE = 5, PAGE_DIGIT_GAP = 4, PAGE_STROKE = 10, PAGE_STROKE_ADVANCE = 21, PAGE_STROKE_WIDE = 18 };
// In time: the lengths as parts of a bar (what is over the stroke and what is under it), and the notes.
static const unsigned char PAGE_PART[15][2] = { { 1, 32 }, { 1, 24 }, { 1, 16 }, { 1, 12 }, { 1, 8 }, { 1, 6 }, { 1, 4 }, { 1, 3 }, { 1, 2 }, { 2, 3 }, { 3, 4 },
                                                { 1, 1 }, { 2, 1 }, { 4, 1 }, { 8, 1 } };
// How long the tape's part lasts as it is heard, in time: the part's length (a place in PAGE_PART) over the tape's
// speed (a half, 1, 2, 4 times; back is as long as on), as a part of a bar.
static const unsigned char PAGE_LASTS[4][15][2] = {
    { { 1, 16 }, { 1, 12 }, { 1, 8 }, { 1, 6 }, { 1, 4 }, { 1, 3 }, { 1, 2 }, { 2, 3 }, { 1, 1 }, { 4, 3 }, { 3, 2 }, { 2, 1 }, { 4, 1 }, { 8, 1 }, { 16, 1 } },
    { { 1, 32 }, { 1, 24 }, { 1, 16 }, { 1, 12 }, { 1, 8 }, { 1, 6 }, { 1, 4 }, { 1, 3 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 1, 1 }, { 2, 1 }, { 4, 1 }, { 8, 1 } },
    { { 1, 64 }, { 1, 48 }, { 1, 32 }, { 1, 24 }, { 1, 16 }, { 1, 12 }, { 1, 8 }, { 1, 6 }, { 1, 4 }, { 1, 3 }, { 3, 8 }, { 1, 2 }, { 1, 1 }, { 2, 1 }, { 4, 1 } },
    { { 1, 128 }, { 1, 96 }, { 1, 64 }, { 1, 48 }, { 1, 32 }, { 1, 24 }, { 1, 16 }, { 1, 12 }, { 1, 8 }, { 1, 6 }, { 3, 16 }, { 1, 4 }, { 1, 2 }, { 1, 1 }, { 2, 1 } } };
static const unsigned char PAGE_NOTE[8] = { 32, 24, 16, 12, 8, 6, 4, 2 };
// The discs: their middle's height, their radius, how far apart their middles are at mix 0; a block of cover that
// holds one.
enum { PAGE_MIDDLE_X = 240, PAGE_MIDDLE_Y = 109, PAGE_RADIUS = 62, PAGE_APART = 118, PAGE_BLOCK = 128 };
enum { PAGE_FRAME_MOST = 100, PAGE_AWAY_MS = 500, PAGE_OFF_SHADE = 102, PAGE_STEP_LEAST = 30, PAGE_STEP_MOST = 400 };
// Where the two stand when the page is first up: a fifth of a right angle either way.
enum { PAGE_TURN_FIRST = 239263000 };

static struct {
    void* canvas;
    int off;                                              // the frame's: everything dark
    unsigned started, ms;                                 // the last frame's clock
    unsigned turn_a, turn_b;                              // the discs' angles: all of 32 bits to a turn
    int run_a, run_b;                                     // how far their lines have run, 65536ths of a pixel, within one line's way to the next
    int reach;                                            // the loop's disc's radius, 256ths
    unsigned beats, beat_ms, step_ms;                     // the steps seen, how long ago the last began, how long the one before it took
    int sound, stir;
    int wave, wave_steps;                                 // the next disc's lines: how far they sway (65536ths of a pixel), and in steps
    unsigned wave_at;                                     // and how far the swaying has run (65536 to a wave)
} page_now;

static unsigned char page_block[PAGE_BLOCK * PAGE_BLOCK];

// ---------------------------------------------------------------- numbers

// The sine of an angle, 16384 for 1.
static int page_sine(unsigned angle) {
    unsigned at = (angle >> 8) & 255u, part = angle & 255u;
    int a = ART_SINE[at], b = ART_SINE[(at + 1u) & 255u];
    return a + (((b - a) * (int)part) >> 8);
}
static int page_cosine(unsigned angle) { return page_sine(angle + 16384u); }

// n / d, for d of less than half of all a word holds and more than 0.
static unsigned page_over(unsigned n, unsigned d) {
    unsigned q = 0, r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((n >> i) & 1u);
        if (r >= d) { r -= d; q |= 1u << i; }
    }
    return q;
}
// What is left of n when all the d in it are taken out.
static unsigned page_rest(unsigned n, unsigned d) {
    unsigned r = 0;
    for (int i = 31; i >= 0; --i) {
        r = (r << 1) | ((n >> i) & 1u);
        if (r >= d) r -= d;
    }
    return r;
}
// The root of n, rounded down.
static unsigned page_root(unsigned n) {
    unsigned r = 0, b = 1u << 30;
    while (b > n) b >>= 2;
    while (b) {
        if (n >= r + b) { n -= r + b; r = (r >> 1) + b; }
        else r >>= 1;
        b >>= 2;
    }
    return r;
}

// n / d in 65536ths, for 0 <= n <= d and d > 0.
static int page_ratio(int n, int d) {
    if (n >= d) return 65536;
    int q = 0;
    for (int i = 0; i < 16; ++i) {
        n <<= 1; q <<= 1;
        if (n >= d) { n -= d; ++q; }
    }
    return q;
}

// A colour between two: `weight` of 256 of the second.
static unsigned page_between(unsigned c0, unsigned c1, int weight) {
    int r = (int)((c0 >> 11) & 31u), g = (int)((c0 >> 5) & 63u), b = (int)(c0 & 31u);
    r += (((int)((c1 >> 11) & 31u) - r) * weight) >> 8;
    g += (((int)((c1 >> 5) & 63u) - g) * weight) >> 8;
    b += (((int)(c1 & 31u) - b) * weight) >> 8;
    return ((unsigned)r << 11) | ((unsigned)g << 5) | (unsigned)b;
}
// A colour as this frame has it: dark while the looper is off.
static unsigned page_pen(unsigned c) { return page_now.off ? page_between(PAGE_BLACK, c, PAGE_OFF_SHADE) : c; }

// ---------------------------------------------------------------- strokes, letters and digits

// A stroke `wide` 256ths of a pixel wide from one place to another, places in 256ths of a pixel, with soft edges:
// along its longer way, pixel by pixel, a short run of cover across it.
static void page_stroke(int x0, int y0, int x1, int y1, unsigned colour, int wide) {
    int ax = x1 > x0 ? x1 - x0 : x0 - x1, ay = y1 > y0 ? y1 - y0 : y0 - y1;
    if (ax == 0 && ay == 0) return;
    int flat = ax >= ay;
    int u0 = flat ? x0 : y0, v0 = flat ? y0 : x0, u1 = flat ? x1 : y1, v1 = flat ? y1 : x1;
    if (u1 < u0) { int t = u0; u0 = u1; u1 = t; t = v0; v0 = v1; v1 = t; }
    int dv = v1 - v0;
    int slope = page_ratio(dv < 0 ? -dv : dv, u1 - u0);
    int s = slope >> 4;
    int half = (((256 + ((((s * s) >> 8) * 106) >> 16)) << 8) >> 9) * wide;   // half the stroke's reach across, 65536ths
    if (dv < 0) slope = -slope;
    int first = (u0 - 1) >> 8, last = u1 >> 8;              // the pixels whose middle is no more than half a pixel off an end
    int v = (v0 << 8) + ((((first << 8) + 128 - u0) * slope) >> 8);
    for (int i = first; i <= last; ++i, v += slope) {
        int top = v - half, bottom = v + half;
        int j0 = top >> 16, j1 = (bottom - 1) >> 16, n = j1 - j0 + 1;
        if (n < 1 || n > 8) continue;
        unsigned char run[8];
        for (int j = 0; j < n; ++j) {
            int low = (j0 + j) << 16, high = low + 65536;
            int c = ((bottom < high ? bottom : high) - (top > low ? top : low)) >> 8;
            run[j] = (unsigned char)(c < 0 ? 0 : c > 255 ? 255 : c);
        }
        if (flat) op1f_paint_mask(page_now.canvas, i, j0, 1, n, run, 1, colour);
        else op1f_paint_mask(page_now.canvas, j0, i, n, 1, run, n, colour);
    }
}

static int page_letter(char c) {
    for (int i = 0; i < (int)ART_LETTERS; ++i) if (ART_LETTER_NAMES[i] == c) return i;
    return -1;
}

// A text's width in 256ths of a pixel. Any character that is no letter of the art is a space.
static int page_text_wide(const char* text) {
    int wide = 0;
    for (; *text; ++text) {
        int i = page_letter(*text);
        wide += i < 0 ? (int)ART_SPACE : (int)ART_ADVANCE[i];
    }
    return wide ? wide - (int)ART_GAP : 0;
}

// A text in the headings' letters: its left end, its right end or its middle at x (a pixel), its top at y.
static void page_text(const char* text, int x, int y, unsigned colour, int align) {
    int at = x << 8;
    if (align == PAGE_RIGHT) at -= page_text_wide(text);
    else if (align == PAGE_MIDDLE) at -= page_text_wide(text) >> 1;
    for (; *text; ++text) {
        int i = page_letter(*text);
        if (i < 0) { at += ART_SPACE; continue; }
        int half = (at + 64) >> 7;                        // the nearer of a whole pixel and half a pixel on
        op1f_paint_mask(page_now.canvas, (half >> 1) - 1, y - 1, ART_LETTER_WIDE, ART_LETTER_TALL,
                        ART_LETTER_COVER + (i * 2 + (half & 1)) * (ART_LETTER_WIDE * ART_LETTER_TALL), ART_LETTER_WIDE, colour);
        at += ART_ADVANCE[i];
    }
}

// A number of 0 to 999 in the large digits, white: its left end or its right end at x, its top at y. Answers how
// wide it is.
static int page_digits(int value, int* digit) {
    int count = 0, hundreds = 0, tens = 0;
    while (value >= 100) { value -= 100; ++hundreds; }
    while (value >= 10) { value -= 10; ++tens; }
    if (hundreds) digit[count++] = hundreds > 9 ? 9 : hundreds;
    if (hundreds || tens) digit[count++] = tens;
    digit[count++] = value;
    return count;
}

// The large digits in a row (PAGE_STROKE: the stroke between the two numbers of a part of a bar).
static int page_row(const int* digit, int count, int x, int y, int align) {
    int wide = -(int)PAGE_DIGIT_GAP;
    for (int i = 0; i < count; ++i) wide += digit[i] == 1 ? PAGE_ONE_ADVANCE : digit[i] == PAGE_STROKE ? PAGE_STROKE_ADVANCE : PAGE_DIGIT_ADVANCE;
    int at = align == PAGE_RIGHT ? x - wide : x;
    for (int i = 0; i < count; ++i) {
        op1f_paint_mask(page_now.canvas, at - 1, y - 1, digit[i] == 1 ? (int)PAGE_ONE_WIDE : digit[i] == PAGE_STROKE ? (int)PAGE_STROKE_WIDE : (int)ART_DIGIT_WIDE, ART_DIGIT_TALL,
                        ART_DIGITS + digit[i] * (ART_DIGIT_WIDE * ART_DIGIT_TALL), ART_DIGIT_WIDE, page_pen(PAGE_COLOUR[PAGE_WHITE]));
        at += digit[i] == 1 ? PAGE_ONE_ADVANCE : digit[i] == PAGE_STROKE ? PAGE_STROKE_ADVANCE : PAGE_DIGIT_ADVANCE;
    }
    return wide;
}

// A part of a bar, as 1/16 or 3/4 (2/1: two bars).
static int page_part(int over, int under, int x, int y, int align) {
    int digit[8], count = page_digits(over < 0 ? 0 : over > 99 ? 99 : over, digit);
    digit[count++] = PAGE_STROKE;
    count += page_digits(under < 0 ? 0 : under > 999 ? 999 : under, digit + count);
    return page_row(digit, count, x, y, align);
}

static int page_number(int value, int x, int y, int align) {
    int digit[3];
    if (value < 0) return 0;
    int count = page_digits(value, digit), wide = page_row(digit, count, x, y, align);
    return wide;
}

// A gauge under a heading at the page's left or right side, its top at y: eleven ticks, and a hand in `colour`
// that stands at `share` of its way (65536 for all of it). It sits under the heading's middle.
static void page_gauge(const char* heading, int side, int y, int share, unsigned colour) {
    int half = page_text_wide(heading) >> 1;
    int cx = side == PAGE_LEFT ? (PAGE_X_LEFT << 8) + half : (PAGE_X_RIGHT << 8) - half, cy = (y + PAGE_GAUGE_DOWN) << 8;
    unsigned white = page_pen(PAGE_COLOUR[PAGE_WHITE]);
    // The tick in the middle is the hand's colour while the hand stands on it.
    int middle = share > 32768 - 300 && share < 32768 + 300;
    for (int i = 0; i < (int)ART_TICKS; ++i)
        page_stroke(cx + ART_TICK[i * 4], cy + ART_TICK[i * 4 + 1], cx + ART_TICK[i * 4 + 2], cy + ART_TICK[i * 4 + 3],
                    middle && i == (int)ART_TICKS / 2 ? colour : white, i == (int)ART_TICKS / 2 ? 563 : 461);
    unsigned angle = (unsigned)((int)ART_HAND_FIRST + (((int)ART_HAND_REACH * (share < 0 ? 0 : share > 65536 ? 65536 : share)) >> 16));
    page_stroke(cx, cy, cx + (((int)ART_HAND * page_sine(angle)) >> 6), cy - (((int)ART_HAND * page_cosine(angle)) >> 6), colour, 614);
    op1f_paint_mask(page_now.canvas, ((cx + 128) >> 8) - ART_DOT_SIDE / 2, (cy >> 8) - ART_DOT_SIDE / 2, ART_DOT_SIDE, ART_DOT_SIDE, ART_DOT, ART_DOT_SIDE, colour);
}

// ---------------------------------------------------------------- a disc of lines

// A disc of lines: its middle at (cx, cy) and its radius `reach`, all three in 256ths of a pixel; its lines `pitch`
// apart, the first `first` from the disc's top (both 65536ths of a pixel), each reaching `half` to either side of
// its middle (65536 for a line of 2), the whole turned by `turn`; only the rows from `top` to `bottom` (256ths of a
// pixel from the disc's middle). Every pixel of the disc's square is asked how far it is from the nearest line and
// from the disc's edge, and the cover is laid over the page in one go. Where page_now.wave is not 0 the lines sway
// to either side by that much along their length, a wave every 28 pixels (in two steps where wave_steps is set).
static void page_disc(int cx, int cy, int reach, int pitch, int first, unsigned turn, int half, unsigned colour, int top, int bottom) {
    if (reach < 256 || pitch < 65536) return;
    int x0 = (cx - reach) >> 8, x1 = (cx + reach + 255) >> 8, y0 = (cy - reach) >> 8, y1 = (cy + reach + 255) >> 8;
    int wide = x1 - x0;
    if (wide < 1 || wide > (int)PAGE_BLOCK || y1 - y0 > (int)PAGE_BLOCK) return;
    int sine = page_sine(turn), cosine = page_cosine(turn);
    int square = reach * reach, rim = reach << 9;                               // within a pixel of the edge: less than `rim` inside it
    int soft = (int)page_over(255u << 16, (unsigned)(reach << 1));
    int step = -sine * 4, dx0 = (x0 << 8) + 128 - cx;
    int rows = 0, row_first = 0;
    int wave = page_now.wave > (pitch >> 2) + (pitch >> 3) ? (pitch >> 2) + (pitch >> 3) : page_now.wave, steps = page_now.wave_steps;
    int wave_step = (cosine * 9) >> 6;                                          // a pixel along the row, in 65536ths of a wave
    unsigned char* out = page_block;
    for (int y = y0; y < y1; ++y) {
        int dy = (y << 8) + 128 - cy;
        if (dy < top || dy >= bottom) continue;
        if (rows == 0) row_first = y;
        ++rows;
        // How far this row's first pixel is past a line, across the lines.
        int across = ((cosine * dy - sine * dx0) >> 6) + (reach << 8) - first;
        int m = (int)page_rest((unsigned)(across + pitch * 128), (unsigned)pitch);
        int dy2 = dy * dy;
        unsigned wave_at = page_now.wave_at + (unsigned)(((cosine * dx0 + sine * dy) >> 14) * 9);
        for (int i = 0, dx = dx0; i < wide; ++i, dx += 256, wave_at += (unsigned)wave_step) {
            int inside = square - dx * dx - dy2, cover = 0;
            if (inside > 0) {
                int near = m;
                if (wave) {
                    int sway = ART_SINE[(wave_at >> 8) & 255u];
                    near += steps ? (sway > 0 ? wave : -wave) : ((wave >> 7) * sway) >> 7;
                    if (near >= pitch) near -= pitch;
                    else if (near < 0) near += pitch;
                }
                near = near < pitch - near ? near : pitch - near;
                cover = half + 32768 - near;
                if (cover > 0) {
                    cover = cover >= 65536 ? 255 : cover >> 8;
                    if (inside < rim) cover = (cover * (((inside >> 8) * soft) >> 16)) >> 8;
                } else cover = 0;
            }
            *out++ = (unsigned char)cover;
            m += step;
            if (m >= pitch) m -= pitch;
            else if (m < 0) m += pitch;
        }
    }
    if (rows) op1f_paint_mask(page_now.canvas, x0, row_first, wide, rows, page_block, wide, colour);
}

// A count of 65536ths of a pixel kept from 0 to a line's way to the next.
static int page_within(int run, int pitch) {
    while (run < 0) run += pitch;
    return run >= pitch ? (int)page_rest((unsigned)run, (unsigned)pitch) : run;
}

// An angle brought to the nearer of the two ways a disc of lines looks the same, and a part of it taken off: so a
// disc that turned comes to lie level again. `part`: 256ths taken off.
static unsigned page_level_again(unsigned turn, int part) {
    int a = (int)turn;
    if (a > 0x40000000) a = (int)((unsigned)a - 0x80000000u);
    else if (a < -0x40000000) a = (int)((unsigned)a + 0x80000000u);
    return (unsigned)(a - (a >> 8) * part);
}

// ---------------------------------------------------------------- a frame

static void page_paint(void* canvas, const PageLook* look) {
    static const int CLOCK[11] = { 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64 };
    // The tape's speeds as turning: all of 32 bits to a turn, a millisecond (0.22 + 0.4 x the speed's root, in radians a second).
    static const int SPIN[8] = { -697240, -537080, -423820, -343720, 343720, 423820, 537080, 697240 };
    static const char* const WAY[4] = { "TAPE", "STRETCH", "BURST", "MASK" };
    page_now.canvas = canvas;

    // The clock: the page moves by the time since its last frame.
    unsigned passed = page_now.started ? look->ms - page_now.ms : 0u;
    if (passed > (unsigned)PAGE_AWAY_MS) passed = 0;
    if (passed > (unsigned)PAGE_FRAME_MOST) passed = PAGE_FRAME_MOST;
    if (!page_now.started) {
        page_now.turn_b = (unsigned)PAGE_TURN_FIRST;
        page_now.turn_a = (unsigned)-(int)PAGE_TURN_FIRST;
        page_now.reach = PAGE_RADIUS << 8;
        page_now.beats = look->beats;
        page_now.step_ms = PAGE_STEP_MOST;
    }
    page_now.started = 1;
    page_now.ms = look->ms;
    page_now.off = look->does == PAGE_OFF;

    int way = look->way < 0 || look->way > PAGE_MASK ? PAGE_TAPE : look->way;
    int tapes = way == PAGE_TAPE || way == PAGE_MASK;     // masked, the loop goes as the tape's
    int mask = way != PAGE_MASK || look->does != PAGE_PLAYS ? 0 : look->mask < 0 ? 0 : look->mask > 256 ? 256 : look->mask;

    int plays = look->does == PAGE_PLAYS, listens = look->does == PAGE_LISTENS, adds = plays && look->adds;
    int mix = look->mix < 0 ? 0 : look->mix > 100 ? 100 : look->mix, clock = look->clock < 0 ? 0 : look->clock > 10 ? 10 : look->clock;
    int grain = look->grain < 0 ? 0 : look->grain > 100 ? 100 : look->grain;
    int amount = look->amount < -50 ? -50 : look->amount > 50 ? 50 : look->amount;
    int ms = (int)passed;

    // What moves. Listening, the left disc alone; a tape turns the two against each other; stretched, their lines
    // run against each other; in bursts, a step begun is a kick.
    int reach = PAGE_RADIUS << 8, hit = 0;
    if (listens) {
        if (tapes) page_now.turn_a -= (unsigned)(ms * 205072);
        else page_now.run_a -= ms * 328;
    }
    if (plays && tapes) {
        int spin = SPIN[look->speed & 7] * ms;
        page_now.turn_b += (unsigned)spin;
        page_now.turn_a -= (unsigned)spin;
        reach = 2540 + (((look->length < 0 ? 0 : look->length > 100 ? 100 : look->length) * 34125) >> 8);
    } else if (plays && way == PAGE_STRETCH) {
        int run = ms * (int)((918u * ART_SHARE[amount < 0 ? -amount : amount]) >> 16);     // 14 pixels a second at the loop's own speed
        if (amount < 0) run = -run;
        page_now.run_b += run;
        page_now.run_a -= run;
    }
    if (plays && way == PAGE_BURST) {
        if (look->beats != page_now.beats) {
            page_now.beats = look->beats;
            page_now.step_ms = page_now.beat_ms < (unsigned)PAGE_STEP_LEAST ? (unsigned)PAGE_STEP_LEAST : page_now.beat_ms > (unsigned)PAGE_STEP_MOST ? (unsigned)PAGE_STEP_MOST : page_now.beat_ms;
            page_now.beat_ms = 0;
            page_now.sound = look->sound;
            page_now.stir = look->stir;
        } else if (page_now.beat_ms < 60000u) page_now.beat_ms += passed;
        int gone = page_now.beat_ms >= page_now.step_ms ? 256 : (int)page_over(page_now.beat_ms << 8, page_now.step_ms);
        hit = ((256 - gone) * (256 - gone)) >> 8;
    } else {
        page_now.beats = look->beats;
        page_now.beat_ms = PAGE_STEP_MOST;
    }
    if (!tapes) {                                         // what turned comes to lie level again
        int part = (ms * 393) >> 8;
        if (part > 256) part = 256;
        page_now.turn_a = page_level_again(page_now.turn_a, part);
        page_now.turn_b = page_level_again(page_now.turn_b, part);
    }
    int ease = (ms * 655) >> 8;
    page_now.reach += ((reach - page_now.reach) * (ease > 256 ? 256 : ease)) >> 8;

    // How close the lines lie: the clock's; stretched, the loop's are the grains', as long as they are.
    int pitch_a = ART_PITCH[clock], pitch_b = pitch_a, half_b = 65536;
    if (way == PAGE_STRETCH) {
        pitch_b = (((4 << 16) + grain * 11796) >> 8) * (int)ART_CLOCK_WIDENS[clock];
        half_b = (pitch_b >> 8) * 39;
        if (half_b < 65536) half_b = 65536;
    }
    page_now.run_a = page_within(page_now.run_a, pitch_a);
    page_now.run_b = page_within(page_now.run_b, pitch_b);
    int first_a = page_within((pitch_a >> 2) + page_now.run_a, pitch_a), first_b = page_within(3 * (pitch_b >> 2) + page_now.run_b, pitch_b);

    // Where the two are, and how light.
    int apart = ((100 - mix) * (((int)PAGE_APART * 256 * 256) / 200)) >> 8;       // half the way between their middles, 256ths
    int xa = (PAGE_MIDDLE_X << 8) - apart, xb = (PAGE_MIDDLE_X << 8) + apart, yc = PAGE_MIDDLE_Y << 8;
    int loud_a = listens ? 256 : (int)page_root((unsigned)(100 - mix) * 655u), loud_b = (int)page_root((unsigned)mix * 655u);
    unsigned speck = PAGE_COLOUR[PAGE_SPECK], ink = PAGE_COLOUR[PAGE_INK], red = PAGE_COLOUR[PAGE_RED];
    unsigned hot = adds ? red : PAGE_COLOUR[PAGE_WHITE];
    unsigned a = page_now.off ? page_between(PAGE_BLACK, speck, 77) : page_between(PAGE_BLACK, speck, 108 + ((148 * loud_a) >> 8));
    if (adds) a = page_between(a, red, 192);
    unsigned lit = page_between(PAGE_BLACK, ink, 108 + ((148 * loud_b) >> 8));
    if (mask) a = page_between(a, PAGE_COLOUR[PAGE_WHITE], (mask * 154) >> 8);
    int bursts = plays && way == PAGE_BURST;
    int sounds = look->sounds < 1 ? 1 : look->sounds > (int)PAGE_SOUNDS ? (int)PAGE_SOUNDS : look->sounds;
    int now = page_now.sound < 0 || page_now.sound >= sounds ? 0 : page_now.sound;
    if (bursts && !adds && look->stirs) a = page_between(a, PAGE_COLOUR[PAGE_WHITE], 141 + ((64 * page_sine(look->ms * 313u)) >> 14));
    int all = 1 << 20;

    // What is played: the left disc. In bursts it gives way to the slice that is kicked.
    page_disc(xa + (bursts ? (now & 1 ? -5 : 5) * hit : 0), yc, PAGE_RADIUS << 8, pitch_a, first_a, page_now.turn_a >> 16, 65536, page_pen(a), -all, all);

    // The loop: the right disc.
    if (!plays) {
        page_disc(xb, yc, PAGE_RADIUS << 8, pitch_b, first_b, page_now.turn_b >> 16, half_b, page_pen(page_between(PAGE_BLACK, ink, 61)), -all, all);
    } else if (tapes) {
        // Broken by the mask, the lines are up to twice as thick (never closing the way to the next) and white.
        // Masked, they sway: the more the further the variance is from its middle (smoothly where the loop is
        // bent, in steps where it is crushed), and half as much again while the loop is broken.
        int thick = 65536 + mask * 256, most = (pitch_b >> 8) * 100;
        if (way == PAGE_MASK) {
            int far = (look->depth < 0 ? 0 : look->depth > 100 ? 100 : look->depth) - 50;
            page_now.wave_steps = far < 0;
            page_now.wave = (far < 0 ? -far : far) * 2360 * (512 + mask) >> 9;
            page_now.wave_at = look->ms * 94u;
        }
        page_disc(xb, yc, page_now.reach, pitch_b, first_b, page_now.turn_b >> 16, thick > most ? most : thick,
                  mask ? page_between(lit, PAGE_COLOUR[PAGE_WHITE], mask) : lit, -all, all);
        page_now.wave = 0;
    } else if (way == PAGE_STRETCH) {
        page_disc(xb, yc, PAGE_RADIUS << 8, pitch_b, first_b, page_now.turn_b >> 16, half_b, adds ? page_between(lit, red, 154) : lit, -all, all);
    } else {
        // Its lines one after the other from the top; those of one sound are a slice, painted in one go, moved to
        // its side: to the left and to the right by turns, and further while its step is fresh.
        static const int THICK[5] = { 65536, 117965, 85197, 65536, 45875 };       // a stirred step's lines: 3.6, 2.6, 2 and 1.4 wide
        int radius = PAGE_RADIUS << 16, begin = 3 * (pitch_b >> 2);
        int slice = -1, from = 0, to = 0;
        for (int y = begin - radius; ; y += pitch_b) {
            int of = -1;
            if (y < radius) {
                of = 0;
                for (int j = 1; j < sounds; ++j) if (y + radius >= (int)(look->cut[j] >> 4) * (2 * PAGE_RADIUS * 16)) of = j;
            }
            if (of != slice) {
                if (slice >= 0) {
                    int side = slice & 1 ? 1 : -1, on = slice == now, wild = on && page_now.stir >= 1 && page_now.stir <= 4;
                    int dx = side * (sounds > 1 ? 768 : 0) + (on ? side * 11 * hit : 0);
                    unsigned colour = on ? page_between(lit, wild ? red : hot, 77 + ((179 * hit) >> 8)) : lit;
                    page_disc(xb + dx, yc, PAGE_RADIUS << 8, pitch_b, begin, 0, wild && hit > 13 ? THICK[page_now.stir] : 65536, colour, from >> 8, to >> 8);
                }
                slice = of;
                from = y - (pitch_b >> 1);
            }
            if (of < 0) break;
            to = y + (pitch_b >> 1);
        }
    }

    // The four corners.
    unsigned white = page_pen(PAGE_COLOUR[PAGE_WHITE]);
    unsigned first = page_pen(PAGE_COLOUR[PAGE_BLUE]), second = page_pen(PAGE_COLOUR[PAGE_OCHRE]), third = white, fourth = page_pen(red);
    int shift = look->shift != 0;
    // The blue knob: the mix; with shift, the dirt.
    page_text(shift ? "DIRT" : "MIX", PAGE_X_LEFT, PAGE_HEAD_TOP, first, PAGE_LEFT);
    page_number(shift ? look->dirt : mix, PAGE_X_LEFT, PAGE_NUMBER_TOP, PAGE_LEFT);
    // The second: the clock; with shift, the smear.
    page_text(shift ? "SMEAR" : "CLOCK", PAGE_X_LEFT, PAGE_HEAD_BOTTOM, second, PAGE_LEFT);
    if (!shift && look->sync) page_text("SYNC", PAGE_X_LEFT + ((page_text_wide("CLOCK") + ART_SPACE + ART_GAP + 255) >> 8), PAGE_HEAD_BOTTOM, white, PAGE_LEFT);
    if (shift) page_number(look->smear, PAGE_X_LEFT, PAGE_NUMBER_BOTTOM, PAGE_LEFT);
    else {
        int wide = page_number(CLOCK[clock], PAGE_X_LEFT, PAGE_NUMBER_BOTTOM, PAGE_LEFT);
        op1f_paint_mask(canvas, PAGE_X_LEFT + wide + PAGE_DIGIT_GAP - 1, PAGE_NUMBER_BOTTOM + PAGE_BIG_DOWN - 1, ART_BIG_WIDE, ART_BIG_TALL, ART_BIG_K, ART_BIG_WIDE, white);
    }
    // The third: the tape's length, the grains', the bursts' speed, the mask's variance (a gauge: nothing in the
    // middle, bent to the right of it, crushed to the left); with shift, as a tape and
    // masked, where the part that plays lies.
    if (shift && way == PAGE_TAPE) {
        page_text("PLACE", PAGE_X_RIGHT, PAGE_HEAD_TOP, third, PAGE_RIGHT);
        page_number(look->place, PAGE_X_RIGHT, PAGE_NUMBER_TOP, PAGE_RIGHT);
    } else if (way == PAGE_BURST && look->sync) {        // in time: the step's note
        page_text("STEP", PAGE_X_RIGHT, PAGE_HEAD_TOP, third, PAGE_RIGHT);
        page_part(1, PAGE_NOTE[7 - (look->step_note & 7)], PAGE_X_RIGHT, PAGE_NUMBER_TOP, PAGE_RIGHT);
    } else if (way == PAGE_BURST) {
        page_text("SPEED", PAGE_X_RIGHT, PAGE_HEAD_TOP, third, PAGE_RIGHT);
        page_gauge("SPEED", PAGE_RIGHT, PAGE_NUMBER_TOP, look->pace * 655, third);
    } else if (way == PAGE_MASK) {
        page_text("VARIANCE", PAGE_X_RIGHT, PAGE_HEAD_TOP, third, PAGE_RIGHT);
        page_gauge("VARIANCE", PAGE_RIGHT, PAGE_NUMBER_TOP, (look->depth < 0 ? 0 : look->depth > 100 ? 100 : look->depth) * 655, third);
    } else {
        // In time the tape's corner says how long a time through lasts as it is heard, and is headed SYNC: the
        // part's length over the tape's speed (a bar at half the speed is two bars).
        page_text(look->sync && way == PAGE_TAPE ? "SYNC" : "LENGTH", PAGE_X_RIGHT, PAGE_HEAD_TOP, third, PAGE_RIGHT);
        int part = look->division < 0 ? 0 : look->division > 14 ? 14 : look->division;
        int pace = look->speed < 0 ? 0 : look->speed > 7 ? 7 : look->speed;
        pace = pace < 4 ? 3 - pace : pace - 4;
        if (!look->sync) page_number(way == PAGE_STRETCH ? grain : look->length, PAGE_X_RIGHT, PAGE_NUMBER_TOP, PAGE_RIGHT);
        else if (way == PAGE_STRETCH) page_part(1, PAGE_NOTE[look->grain_note & 7], PAGE_X_RIGHT, PAGE_NUMBER_TOP, PAGE_RIGHT);
        else page_part(PAGE_LASTS[pace][part][0], PAGE_LASTS[pace][part][1], PAGE_X_RIGHT, PAGE_NUMBER_TOP, PAGE_RIGHT);
    }
    // The red one: the speed or the sense, with shift and without.
    if (way == PAGE_BURST || way == PAGE_MASK) {
        page_text("SENSE", PAGE_X_RIGHT, PAGE_HEAD_BOTTOM, fourth, PAGE_RIGHT);
        page_number(look->sense, PAGE_X_RIGHT, PAGE_NUMBER_BOTTOM, PAGE_RIGHT);
    } else {
        page_text("SPEED", PAGE_X_RIGHT, PAGE_HEAD_BOTTOM, fourth, PAGE_RIGHT);
        page_gauge("SPEED", PAGE_RIGHT, PAGE_NUMBER_BOTTOM, way == PAGE_STRETCH ? (amount + 50) * 655 : (look->speed & 7) * 9362, fourth);
    }

    // The way of playing under the discs; red, with a dot before it, while the loop is added to.
    if (look->name) {
        page_text(WAY[way], PAGE_NAME_X, PAGE_NAME_Y, adds ? red : page_pen(ink), PAGE_MIDDLE);
        if (adds) op1f_paint_mask(canvas, PAGE_NAME_X - (page_text_wide(WAY[way]) >> 9) - 11 - ART_DOT_SIDE / 2, PAGE_NAME_Y + 6 - ART_DOT_SIDE / 2, ART_DOT_SIDE, ART_DOT_SIDE, ART_DOT, ART_DOT_SIDE, red);
    }
}
