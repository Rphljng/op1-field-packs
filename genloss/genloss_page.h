// genloss_page.h: what genloss's page shows, painted anew at every frame on the base's blank page, which is black.
//
//   In the four corners, the four knobs: a small heading in the knob's colour (blue top left, ochre bottom left, grey
//   top right, red bottom right) and under it the value, a large white number of thin strokes. With shift held the
//   headings and the numbers are those of the four values the knobs turn then.
//   In the middle, a picture of the machine the model stands for, drawn in lines: a video cassette (vhs), the cassette
//   with its copies behind it (vhs 3), a four-track recorder (porta), a television (cam), a dictation machine (dict),
//   a child's recorder (toy), a compact cassette (cassette), a reel deck (reel). In each, the blue part moves with
//   wow, the ochre part with flutter, the white part shows saturate and the red part mix. Failure crinkles the tape
//   that runs around the reels (porta, dict, toy) or from the reels to the head (reel), pulls a loop of it out of
//   the cassettes' underside (vhs, vhs 3, cassette), or snows on the television; a drop of the sound darkens the
//   picture while it lasts, a snag stops the reels and jolts it; hiss sprinkles it; a pop is a small cross, rare
//   while failure is low.
//   Under the picture, the model's name, and which of failure's kinds are left out when not all play.
//
// Everything is drawn from strokes of the pack's own (genloss_art.h, made by genloss_art.py); nothing is the unit's.
// Whole numbers only: no division, no fraction. Angles are 65536 to a turn, places of a stroke 256 to a pixel.
//
// Who takes this file in says before it what the base's paint helpers are (op1f_paint_box, op1f_paint_mask): the
// pack's source through the card's header, a computer's test with stand-ins of its own (tests/genloss_look.cpp), so
// the page can be looked at before it goes onto a unit.

#include "genloss_art.h"

#define PAGE_RGB(r, g, b) ((((unsigned)(r) & 0xf8u) << 8) | (((unsigned)(g) & 0xfcu) << 3) | (((unsigned)(b) & 0xffu) >> 3))
enum { PAGE_INK, PAGE_CYAN, PAGE_BLUE, PAGE_OCHRE, PAGE_WHITE, PAGE_RED, PAGE_DIM, PAGE_SPECK, PAGE_COLOURS };
static const unsigned PAGE_COLOUR[PAGE_COLOURS] = {
    PAGE_RGB(0xe9, 0xed, 0xcf), PAGE_RGB(0x8f, 0xd3, 0xea), PAGE_RGB(0x3f, 0xa2, 0xee), PAGE_RGB(0xe9, 0xa5, 0x3a),
    PAGE_RGB(0xf2, 0xf5, 0xf8), PAGE_RGB(0xff, 0x3d, 0x1f), PAGE_RGB(0x4e, 0x54, 0x70), PAGE_RGB(0x9a, 0xa3, 0xc8) };
enum { PAGE_BLACK = 0 };

// The pictures, in the order the red knob's clicks go through the machines.
enum { PAGE_VHS, PAGE_VHS_3, PAGE_PORTA, PAGE_CAM, PAGE_DICT, PAGE_TOY, PAGE_CASSETTE, PAGE_REEL, PAGE_PICTURES };
// What the sound tells the page, in one word: bit 0 a drop is on, bits 8 to 15 the snags begun, 16 to 23 the drops
// begun, 24 to 31 the blocks played, each count going round.
enum { PAGE_HEARD_DROP = 1, PAGE_HEARD_SNAGS = 0xff00, PAGE_HEARD_DROPS = 0xff0000, PAGE_HEARD_BLOCKS_AT = 24 };

// A frame's page.
//   value    wow, flutter, saturate, mix as the sound plays them, 0 to 100; less than 0 for one not known
//   more     high, low, failure, hiss
//   picture  which machine's, PAGE_VHS to PAGE_REEL
//   name     the model's name in capitals
//   fails    0 all of failure, 1 drops and crinkles, 2 snags and pops, 3 neither
//   shift    not 0 while shift is held
//   off      not 0 while the effect is switched off: the picture stands still, dark
//   ms       the frame's clock
//   heard    the word above, as the sound left it
struct PageLook { int value[4], more[4], picture; const char* name; int fails, shift, off; unsigned ms, heard; };

enum { PAGE_LEFT = 0, PAGE_RIGHT = 1, PAGE_MIDDLE = 2 };
// Where things are: the headings and the numbers 15 pixels from the sides, the top heading as far from the top as the
// bottom number from the bottom.
enum { PAGE_X_LEFT = 16, PAGE_X_RIGHT = 464, PAGE_HEAD_TOP = 10, PAGE_NUMBER_TOP = 31, PAGE_HEAD_BOTTOM = 153, PAGE_NUMBER_BOTTOM = 174,
       PAGE_NAME_X = 240, PAGE_NAME_Y = 203 };
enum { PAGE_DIGIT_ADVANCE = 34, PAGE_ONE_ADVANCE = 8, PAGE_ONE_WIDE = 5, PAGE_DIGIT_GAP = 4 };
// How long a drop darkens the picture at the least, a snag jolts it, and a pop's cross shows: milliseconds.
enum { PAGE_DROP_MS = 80, PAGE_SNAG_MS = 100, PAGE_POP_MS = 90, PAGE_FRAME_MOST = 100, PAGE_AWAY_MS = 500 };
enum { PAGE_OFF_SHADE = 90, PAGE_DROP_SHADE = 56, PAGE_SNAG_JOLT = 3 };

static struct {
    void* canvas;
    int jolt;                                             // the picture's shift to the right, for a snag
    unsigned pen[PAGE_COLOURS];                           // this frame's colours: darker for a drop, and while switched off
    unsigned started, ms;                                 // the last frame's clock
    unsigned clock;                                       // milliseconds the page has moved
    unsigned turn;                                        // the reels' angle
    unsigned roll;                                        // the television's bars: 1024ths of a pixel, round its height
    unsigned noise;                                       // the random numbers' word, never 0
    unsigned heard;                                       // the sound's word at the last frame
    unsigned drop_left, snag_left, pop_left;              // milliseconds
    int pop_x, pop_y;
    // the frame's own
    int wow, flutter, saturate, mix, drops, snags, hiss, still;
    int wobble, jitter;                                   // the blue reel's way to the side and the ochre one's up or down, pixels
} page_now;

// ---------------------------------------------------------------- numbers

static unsigned page_random() {
    unsigned n = page_now.noise ? page_now.noise : 0x2545f491u;
    n ^= n << 13; n ^= n >> 17; n ^= n << 5;
    page_now.noise = n;
    return n;
}

// The sine of an angle, 16384 for 1.
static int page_sine(unsigned angle) {
    unsigned at = (angle >> 8) & 255u, part = angle & 255u;
    int a = ART_SINE[at], b = ART_SINE[(at + 1u) & 255u];
    return a + (((b - a) * (int)part) >> 8);
}
static int page_cosine(unsigned angle) { return page_sine(angle + 16384u); }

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

// `of` hundredths of n, rounded: for a value of 0 to 100.
static int page_part(int of, int n) { return (of * n * 41 + 2048) >> 12; }

// A colour darkened: `weight` of 256.
static unsigned page_shade(unsigned c, unsigned weight) {
    return (((((c >> 11) & 31u) * weight) >> 8) << 11) | (((((c >> 5) & 63u) * weight) >> 8) << 5) | (((c & 31u) * weight) >> 8);
}

// ---------------------------------------------------------------- strokes

static void page_box(int x, int y, int w, int h, unsigned colour) {
    op1f_paint_box(page_now.canvas, x + page_now.jolt, y, w, h, colour);
}
// A level and an upright stroke of 2, each end a pixel on.
static void page_level(int x0, int x1, int y, unsigned colour) { page_box(x0 - 1, y - 1, x1 - x0 + 2, 2, colour); }
static void page_upright(int x, int y0, int y1, unsigned colour) { page_box(x - 1, y0 - 1, 2, y1 - y0 + 2, colour); }

// A stroke of 2 from one place to another, places in 256ths of a pixel, with soft edges: along its longer way, pixel
// by pixel, a short run of cover across it.
static void page_stroke(int x0, int y0, int x1, int y1, unsigned colour) {
    int ax = x1 > x0 ? x1 - x0 : x0 - x1, ay = y1 > y0 ? y1 - y0 : y0 - y1;
    if (ax == 0 && ay == 0) return;
    int flat = ax >= ay;
    int u0 = flat ? x0 : y0, v0 = flat ? y0 : x0, u1 = flat ? x1 : y1, v1 = flat ? y1 : x1;
    if (u1 < u0) { int t = u0; u0 = u1; u1 = t; t = v0; v0 = v1; v1 = t; }
    int dv = v1 - v0;
    int slope = page_ratio(dv < 0 ? -dv : dv, u1 - u0);
    int s = slope >> 4;
    int half = (256 + ((((s * s) >> 8) * 106) >> 16)) << 8;   // half the stroke's reach across, 65536ths: 1 to 1.41 pixels
    if (dv < 0) slope = -slope;
    int first = (u0 - 1) >> 8, last = u1 >> 8;              // the pixels whose middle is no more than half a pixel off an end
    int v = (v0 << 8) + ((((first << 8) + 128 - u0) * slope) >> 8);
    for (int i = first; i <= last; ++i, v += slope) {
        int top = v - half, bottom = v + half;
        int j0 = top >> 16, j1 = (bottom - 1) >> 16, n = j1 - j0 + 1;
        if (n < 1 || n > 6) continue;
        unsigned char run[6];
        for (int j = 0; j < n; ++j) {
            int low = (j0 + j) << 16, high = low + 65536;
            int c = ((bottom < high ? bottom : high) - (top > low ? top : low)) >> 8;
            run[j] = (unsigned char)(c < 0 ? 0 : c > 255 ? 255 : c);
        }
        if (flat) op1f_paint_mask(page_now.canvas, i + page_now.jolt, j0, 1, n, run, 1, colour);
        else op1f_paint_mask(page_now.canvas, j0 + page_now.jolt, i, n, 1, run, n, colour);
    }
}
// The same between whole pixels.
static void page_line(int x0, int y0, int x1, int y1, unsigned colour) { page_stroke(x0 << 8, y0 << 8, x1 << 8, y1 << 8, colour); }

// A ring's cover, or 0 for a radius that has none.
static const unsigned char* page_ring_cover(int r) {
    for (int i = 0; i < (int)ART_RINGS; ++i) if (ART_RING_RADIUS[i] == r) return ART_RING_COVER + ART_RING_AT[i];
    return 0;
}
static void page_ring(int cx, int cy, int r, unsigned colour) {
    const unsigned char* cover = page_ring_cover(r);
    int side = 2 * r + 2;
    if (cover) op1f_paint_mask(page_now.canvas, cx - r - 1 + page_now.jolt, cy - r - 1, side, side, cover, side, colour);
}
static void page_disc(int cx, int cy, int r, unsigned colour) {
    if (r < (int)ART_DISC_FIRST) r = ART_DISC_FIRST;
    if (r > (int)ART_DISC_LAST) r = ART_DISC_LAST;
    int side = 2 * r + 2;
    op1f_paint_mask(page_now.canvas, cx - r - 1 + page_now.jolt, cy - r - 1, side, side, ART_DISC_COVER + ART_DISC_AT[r - ART_DISC_FIRST], side, colour);
}

// A box of strokes with round corners of radius k: four quarters of k's ring and four straight strokes.
static void page_round(int x, int y, int w, int h, int k, unsigned colour) {
    const unsigned char* cover = page_ring_cover(k);
    if (cover == 0) return;
    int q = k + 1, side = 2 * k + 2, j = page_now.jolt;
    void* canvas = page_now.canvas;
    op1f_paint_mask(canvas, x - 1 + j, y - 1, q, q, cover, side, colour);
    op1f_paint_mask(canvas, x + w - k + j, y - 1, q, q, cover + q, side, colour);
    op1f_paint_mask(canvas, x - 1 + j, y + h - k, q, q, cover + q * side, side, colour);
    op1f_paint_mask(canvas, x + w - k + j, y + h - k, q, q, cover + q * side + q, side, colour);
    page_box(x + k, y - 1, w - 2 * k, 2, colour);
    page_box(x + k, y + h - 1, w - 2 * k, 2, colour);
    page_box(x - 1, y + k, 2, h - 2 * k, colour);
    page_box(x + w - 1, y + k, 2, h - 2 * k, colour);
}

// ---------------------------------------------------------------- letters and digits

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

// A number of 0 to 999 in the large digits, white: its left end or its right end at x, its top at y.
static void page_number(int value, int x, int y, int align) {
    int digit[3], count = 0, hundreds = 0, tens = 0;
    if (value < 0) return;
    while (value >= 100) { value -= 100; ++hundreds; }
    while (value >= 10) { value -= 10; ++tens; }
    if (hundreds) digit[count++] = hundreds > 9 ? 9 : hundreds;
    if (hundreds || tens) digit[count++] = tens;
    digit[count++] = value;
    int wide = -(int)PAGE_DIGIT_GAP;
    for (int i = 0; i < count; ++i) wide += digit[i] == 1 ? PAGE_ONE_ADVANCE : PAGE_DIGIT_ADVANCE;
    int at = align == PAGE_RIGHT ? x - wide : x;
    for (int i = 0; i < count; ++i) {
        op1f_paint_mask(page_now.canvas, at - 1, y - 1, digit[i] == 1 ? (int)PAGE_ONE_WIDE : (int)ART_DIGIT_WIDE, ART_DIGIT_TALL,
                        ART_DIGITS + digit[i] * (ART_DIGIT_WIDE * ART_DIGIT_TALL), ART_DIGIT_WIDE, PAGE_COLOUR[PAGE_WHITE]);
        at += digit[i] == 1 ? PAGE_ONE_ADVANCE : PAGE_DIGIT_ADVANCE;
    }
}

// ---------------------------------------------------------------- the pictures' parts

// A reel: a ring, its hub and three spokes, turned by `angle`.
static void page_reel(int cx, int cy, int r, unsigned angle, unsigned colour) {
    page_ring(cx, cy, r, colour);
    page_ring(cx, cy, 3, colour);
    for (unsigned i = 0; i < 3u; ++i) {
        int c = page_cosine(angle + i * 21845u), s = page_sine(angle + i * 21845u);
        page_stroke((cx << 8) + ((5 * c) >> 6), (cy << 8) + ((5 * s) >> 6), (cx << 8) + (((r - 3) * c) >> 6), (cy << 8) + (((r - 3) * s) >> 6), colour);
    }
}

// How far failure has the tape crinkle: 256 from 90 on.
static int page_slack() {
    int f = (page_now.drops * 728) >> 8;
    return f > 256 ? 256 : f;
}

// How a crinkled tape leaves its straight way at one place of it: three waves that run along it, 16384 for the
// most. `a`, `b`, `c`: the place's angle in each wave; `turn`: an angle more in the first.
static int page_crinkle(unsigned a, unsigned b, unsigned c, unsigned turn) {
    unsigned clock = page_now.clock;
    return (9011 * page_sine(a - clock * 52u + turn) + 4915 * page_sine(b + clock * 83u + turn) + 2458 * page_sine(c - clock * 136u)) >> 14;
}

// The tape around two reels of radius r, the left one's middle at (left, y), the right one's at (right, y + the
// ochre reel's jitter): a stroke over them and one under them, straight at failure 0. With failure they crinkle,
// the lower one more, and the lower one sags; `room` is how far, in pixels, at the most.
static void page_belt(int left, int right, int y, int r, int room) {
    int f = page_slack();
    for (int side = -1; side <= 1; side += 2) {
        int most = (room * (side < 0 ? 102 : 154) * f) >> 8;
        int sag = side > 0 ? (room * 102 * ((f * f) >> 8)) >> 8 : 0;
        int was_x = 0, was_y = 0;
        for (int k = 0; k <= 28; ++k) {
            int e = page_sine((unsigned)k * 1170u);
            int w = page_crinkle((unsigned)k * 5851u, (unsigned)k * 14043u, (unsigned)k * 25704u, side > 0 ? 10430u : (unsigned)-10430);
            int to_x = (left << 8) + (((right - left) * k * 2341) >> 8);
            int to_y = (y << 8) + ((page_now.jitter * 256 * k * 2341) >> 16) + side * (r << 8) + ((sag * e) >> 14) + (((((most * e) >> 14)) * w) >> 14);
            if (k) page_stroke(was_x, was_y, to_x, to_y, page_now.pen[PAGE_INK]);
            was_x = to_x; was_y = to_y;
        }
    }
}

// A length of tape from one place to another, as the belt's lower stroke: crinkled across its way, which (nx, ny)
// says in 256ths, and sagging. `turn`: an angle that sets it apart from another length.
static void page_band(int x0, int y0, int x1, int y1, int nx, int ny, int room, unsigned turn) {
    int f = page_slack();
    int most = (room * 154 * f) >> 8, sag = (room * 128 * ((f * f) >> 8)) >> 8;
    int was_x = 0, was_y = 0;
    for (int k = 0; k <= 32; ++k) {
        int e = page_sine((unsigned)k * 1024u);
        int d = (((most * e) >> 14) * page_crinkle((unsigned)k * 5120u, (unsigned)k * 12288u, (unsigned)k * 22487u, turn)) >> 14;
        int to_x = (x0 << 8) + (x1 - x0) * k * 8 + ((d * nx) >> 8);
        int to_y = (y0 << 8) + (y1 - y0) * k * 8 + ((d * ny) >> 8) + ((sag * e) >> 14);
        if (k) page_stroke(was_x, was_y, to_x, to_y, page_now.pen[PAGE_INK]);
        was_x = to_x; was_y = to_y;
    }
}

// A loop of tape pulled out of a machine's underside at (x, y): a small bow from failure 3 on, longer, wider and
// more tangled the higher failure is.
static void page_loop(int x, int y) {
    int f = page_now.drops;
    if (f < 3) return;
    unsigned clock = page_now.clock;
    int sway = (page_sine(clock * 14u) * 10430) >> 14;    // an angle of up to a radian either way
    int wide = (10 << 8) + f * 38, deep = (4 << 8) + f * 77;
    int was_x = 0, was_y = 0;
    for (int k = 0; k <= 40; ++k) {
        int e = page_sine((unsigned)k * 819u);
        int to_x = (x << 8) + ((wide * (2 * k - 40) * 1638) >> 16) + ((((f * 56 * e) >> 14) * page_sine((unsigned)(k * 4915 + sway))) >> 14);
        int to_y = (y << 8) + ((deep * e) >> 14) + ((((f * 15 * e) >> 14) * page_sine((unsigned)k * 8192u + clock * 23u)) >> 14);
        if (k) page_stroke(was_x, was_y, to_x, to_y, page_now.pen[PAGE_INK]);
        was_x = to_x; was_y = to_y;
    }
}

// Three bars that rise to the right, lit up to saturate.
static void page_bars(int x, int bottom) {
    for (int i = 0; i < 3; ++i) {
        int tall = 8 + i * 7;
        page_box(x + i * 6, bottom - tall, 3, tall, page_now.pen[i * 100 < page_now.saturate * 3 ? PAGE_WHITE : PAGE_DIM]);
    }
}

// ---------------------------------------------------------------- the pictures

// The video cassette's outline, moved; and all of it.
static void page_vhs_shell(int dx, int dy, unsigned colour) { page_round(150 + dx, 54 + dy, 180, 100, 8, colour); }
static void page_vhs(int copies) {
    const unsigned* pen = page_now.pen;
    if (copies) page_box(151, 55, 178, 98, PAGE_BLACK);   // over the copies behind it
    page_vhs_shell(0, 0, pen[PAGE_INK]);
    page_round(170, 84, 56, 40, 5, pen[PAGE_CYAN]);
    page_round(254, 84, 56, 40, 5, pen[PAGE_CYAN]);
    page_level(152, 328, 142, pen[PAGE_INK]);
    page_reel(198 + page_now.wobble, 104, 15, page_now.turn, pen[PAGE_BLUE]);
    page_reel(282, 104 + page_now.jitter, 15, page_now.turn, pen[PAGE_OCHRE]);
    page_box(178, 62, page_part(page_now.mix, 124), 14, pen[PAGE_RED]);
    page_round(176, 60, 128, 18, 3, pen[PAGE_INK]);
    page_bars(233, 122);
    page_loop(240, 154);
}
static void page_vhs_3() {
    int shake = page_now.still ? 0 : (page_sine(page_now.clock * 94u) * page_now.drops * 15) >> 22;
    page_vhs_shell(16 + shake, -16, page_now.pen[PAGE_DIM]);
    page_vhs_shell(8 - shake, -8, page_now.pen[PAGE_CYAN]);
    page_vhs(1);
}

static void page_porta() {
    const unsigned* pen = page_now.pen;
    page_round(140, 46, 200, 118, 8, pen[PAGE_INK]);
    page_round(152, 58, 88, 58, 5, pen[PAGE_CYAN]);
    page_belt(176 + page_now.wobble, 216, 86, 12, 11);
    page_reel(176 + page_now.wobble, 86, 12, page_now.turn, pen[PAGE_BLUE]);
    page_reel(216, 86 + page_now.jitter, 12, page_now.turn, pen[PAGE_OCHRE]);
    for (int i = 0; i < 4; ++i) {                         // four faders, riding higher with saturate
        int x = 262 + i * 18;
        page_upright(x, 62, 118, pen[PAGE_DIM]);
        int ride = (page_now.saturate * (5046 + ((2163 * page_sine((unsigned)i * 19817u + page_now.clock * 31u)) >> 14))) >> 14;
        page_box(x - 5, 109 - ride, 10, 6, pen[PAGE_WHITE]);
    }
    for (int i = 0; i < 5; ++i) page_round(154 + i * 17, 126, 12, 10, 2, pen[PAGE_INK]);
    page_box(152, 146, page_part(page_now.mix, 176), 6, pen[PAGE_RED]);
    page_round(150, 144, 180, 10, 3, pen[PAGE_INK]);
}

// The television: its picture goes with failure and snow comes, as on a set that has lost its station.
static void page_cam() {
    const unsigned* pen = page_now.pen;
    static const unsigned char SUN[13] = { 5, 6, 6, 8, 9, 10, 11, 12, 12, 14, 14, 15, 15 };
    page_round(140, 30, 200, 152, 12, pen[PAGE_INK]);
    page_round(152, 42, 144, 116, 8, pen[PAGE_CYAN]);
    page_ring(316, 66, 8, pen[PAGE_INK]);
    page_ring(316, 92, 8, pen[PAGE_INK]);
    for (int i = 0; i < 4; ++i) page_level(306, 326, 116 + i * 8, pen[PAGE_INK]);
    page_line(170, 182, 160, 194, pen[PAGE_INK]);
    page_line(310, 182, 320, 194, pen[PAGE_INK]);
    int clear = 256 - ((page_now.drops * 596) >> 8);      // what is left of the picture: 1 - failure / 110, an eighth at the least
    if (clear < 31) clear = 31;
    unsigned blue = page_shade(pen[PAGE_BLUE], (unsigned)clear), ochre = page_shade(pen[PAGE_OCHRE], (unsigned)clear);
    for (int j = 0; j < 4; ++j) {                         // four lines that sway with wow
        int was = 0;
        for (int x = 160; x <= 288; x += 8) {
            int y = ((64 + j * 18) << 8) + ((page_sine((unsigned)(x * 626 + j * 10430) + page_now.clock * 31u) * page_now.wow * 18) >> 14);
            if (x > 160) page_stroke((x - 8) << 8, was, x << 8, y, blue);
            was = y;
        }
    }
    for (int x = 160; x < 288; x += 16) {                 // a broken line that jumps with flutter
        int jump = page_now.still ? 0 : (((int)(page_random() & 0xffffu) - 32768) * page_now.flutter * 26) >> 24;
        page_box(x - 1, 141 + jump, 12, 3, ochre);
    }
    page_ring(262, 72, SUN[page_part(page_now.saturate, 12)], page_shade(pen[PAGE_WHITE], (unsigned)clear));
    page_disc(166, 54, 2 + page_part(page_now.mix, 4), page_shade(pen[PAGE_RED], (unsigned)clear));
    if (page_now.still) return;
    int flakes = page_now.drops * 4 + page_now.hiss;      // snow
    for (int i = 0; i < flakes; ++i) {
        unsigned r = page_random();
        page_box(155 + (int)(((r & 0xffffu) * 138u) >> 16), 45 + (int)((((r >> 16) & 255u) * 110u) >> 8), (r >> 24) < 77u ? 3 : 2, 2,
                 pen[(r >> 24) & 1u ? PAGE_WHITE : PAGE_SPECK]);
    }
    if (page_now.drops > 5) {                             // and bars of it that roll down
        int rows = 1 + ((page_now.drops * 41) >> 10);
        for (int r = 0; r < rows; ++r) {
            int y = (int)(page_now.roll >> 10) + r * 9;
            while (y >= 106) y -= 106;
            for (int x = 156; x < 288; x += 10) {
                int in = (int)((page_random() & 0xffffu) * 5u >> 16);
                page_box(x + in, 45 + y, 8 - in, 3, pen[PAGE_WHITE]);
            }
        }
    }
}

static void page_dict() {
    const unsigned* pen = page_now.pen;
    page_round(196, 22, 88, 172, 10, pen[PAGE_INK]);
    page_round(208, 34, 64, 40, 5, pen[PAGE_CYAN]);
    page_belt(226 + ((page_now.wobble * 154) >> 8), 254, 54, 9, 6);
    page_reel(226 + ((page_now.wobble * 154) >> 8), 54, 9, page_now.turn, pen[PAGE_BLUE]);
    page_reel(254, 54 + page_now.jitter, 9, page_now.turn, pen[PAGE_OCHRE]);
    for (int i = 0; i < 6; ++i) page_level(214, 266, 90 + i * 7, pen[i * 100 < page_now.saturate * 6 ? PAGE_WHITE : PAGE_DIM]);   // its grille
    for (int i = 0; i < 4; ++i) page_round(210 + i * 16, 140, 11, 10, 2, pen[PAGE_INK]);
    page_ring(240, 172, 10, pen[PAGE_INK]);
    page_disc(240, 172, 3 + page_part(page_now.mix, 5), pen[PAGE_RED]);
    page_line(284, 40, 300, 44, pen[PAGE_CYAN]);          // its strap
    page_line(300, 44, 304, 70, pen[PAGE_CYAN]);
    page_line(304, 70, 296, 96, pen[PAGE_CYAN]);
}

static void page_toy() {
    const unsigned* pen = page_now.pen;
    page_round(158, 62, 164, 112, 14, pen[PAGE_INK]);
    page_upright(196, 36, 62, pen[PAGE_INK]);             // its handle
    page_level(196, 284, 36, pen[PAGE_INK]);
    page_upright(284, 36, 62, pen[PAGE_INK]);
    page_upright(208, 48, 62, pen[PAGE_INK]);
    page_level(208, 272, 48, pen[PAGE_INK]);
    page_upright(272, 48, 62, pen[PAGE_INK]);
    page_round(172, 78, 84, 52, 6, pen[PAGE_CYAN]);
    page_belt(198 + page_now.wobble, 232, 104, 12, 9);
    page_reel(198 + page_now.wobble, 104, 12, page_now.turn, pen[PAGE_BLUE]);
    page_reel(232, 104 + page_now.jitter, 12, page_now.turn, pen[PAGE_OCHRE]);
    page_ring(288, 104, 20, pen[PAGE_INK]);               // its loudspeaker
    for (int i = 0; i < 3; ++i) page_ring(288, 104, 5 + i * 5, pen[i * 100 < page_now.saturate * 3 + 1 ? PAGE_WHITE : PAGE_DIM]);
    for (int i = 0; i < 4; ++i) page_round(176 + i * 20, 142, 14, 14, 3, pen[PAGE_INK]);
    int was_x = 324 << 8, was_y = 150 << 8;               // its microphone on a curly cord
    for (int k = 1; k <= 20; ++k) {
        int to_x = (324 << 8) + k * 179 + ((page_sine((unsigned)k * 14602u) * 5) >> 6), to_y = (150 << 8) + k * 461;
        page_stroke(was_x, was_y, to_x, to_y, pen[PAGE_RED]);
        was_x = to_x; was_y = to_y;
    }
    page_disc(340, 192, 3 + page_part(page_now.mix, 4), pen[PAGE_RED]);
}

static void page_cassette() {
    const unsigned* pen = page_now.pen;
    page_round(150, 48, 180, 114, 8, pen[PAGE_INK]);
    page_box(164, 58, page_part(page_now.mix, 152), 30, pen[PAGE_RED]);
    page_round(162, 56, 156, 34, 4, pen[PAGE_INK]);
    page_round(184, 98, 112, 36, 6, pen[PAGE_CYAN]);
    page_reel(208 + page_now.wobble, 116, 11, page_now.turn, pen[PAGE_BLUE]);
    page_reel(272, 116 + page_now.jitter, 11, page_now.turn, pen[PAGE_OCHRE]);
    page_bars(232, 130);
    page_line(178, 162, 188, 148, pen[PAGE_INK]);
    page_level(188, 292, 148, pen[PAGE_INK]);
    page_line(292, 148, 302, 162, pen[PAGE_INK]);
    page_loop(240, 162);
}

static void page_reel_deck() {
    const unsigned* pen = page_now.pen;
    unsigned slow = (page_now.turn * 154u) >> 8;
    page_round(150, 104, 180, 90, 8, pen[PAGE_INK]);
    page_reel(196 + page_now.wobble, 70, 38, slow, pen[PAGE_BLUE]);
    page_ring(196 + page_now.wobble, 70, 14, pen[PAGE_INK]);
    page_reel(284, 70 + page_now.jitter, 38, slow, pen[PAGE_OCHRE]);
    page_ring(284, 70 + page_now.jitter, 14, pen[PAGE_INK]);
    page_band(168 + page_now.wobble, 96, 226, 150, -175, 187, 9, 0u);              // the tape's way past the head
    page_level(226, 254, 150, pen[PAGE_INK]);
    page_band(254, 150, 312, 96 + page_now.jitter, 175, 187, 9, 20860u);
    page_box(232, 146, 16, 10, pen[PAGE_WHITE]);
    page_round(166, 160, 44, 26, 3, pen[PAGE_CYAN]);      // two meters, their needles further over with saturate
    page_round(270, 160, 44, 26, 3, pen[PAGE_CYAN]);
    unsigned needle = (unsigned)(-23989 + page_now.saturate * 146 + ((page_sine(page_now.clock * 115u) * 521) >> 14));
    page_stroke(188 << 8, 183 << 8, (188 << 8) + ((17 * page_cosine(needle)) >> 6), (183 << 8) + ((17 * page_sine(needle)) >> 6), pen[PAGE_WHITE]);
    page_stroke(292 << 8, 183 << 8, (292 << 8) + ((17 * page_cosine(needle + 1043u)) >> 6), (183 << 8) + ((17 * page_sine(needle + 1043u)) >> 6), pen[PAGE_WHITE]);
    page_disc(240, 176, 2 + page_part(page_now.mix, 4), pen[PAGE_RED]);
}

// ---------------------------------------------------------------- a frame

static void page_paint(void* canvas, const PageLook* look) {
    static const char HEAD[2][4][10] = { { "WOW", "FLUTTER", "SATURATE", "MIX" }, { "HIGH", "LOW", "FAIL", "HISS" } };
    static const char LEFT_OUT[4][10] = { "", "NO SNAG", "NO DROP", "NO FAIL" };
    static const int KNOB[4] = { PAGE_BLUE, PAGE_OCHRE, PAGE_WHITE, PAGE_RED };
    page_now.canvas = canvas;

    // The clock: the page moves by the time since its last frame, and not at all while switched off.
    unsigned passed = page_now.started ? look->ms - page_now.ms : 0u;
    int fresh = !page_now.started || passed > (unsigned)PAGE_AWAY_MS;
    if (passed > (unsigned)PAGE_FRAME_MOST) passed = PAGE_FRAME_MOST;
    page_now.started = 1;
    page_now.ms = look->ms;
    int off = look->off != 0;

    // What the sound did since: a drop darkens the picture, a snag stops the reels and jolts it.
    unsigned changed = look->heard ^ page_now.heard;
    page_now.heard = look->heard;
    if (fresh || off) {
        page_now.drop_left = page_now.snag_left = page_now.pop_left = 0;
    } else {
        if (changed & (unsigned)PAGE_HEARD_DROPS) page_now.drop_left = PAGE_DROP_MS;
        if (changed & (unsigned)PAGE_HEARD_SNAGS) page_now.snag_left = PAGE_SNAG_MS;
    }
    int playing = !off && (changed >> PAGE_HEARD_BLOCKS_AT) != 0;
    int dropped = page_now.drop_left != 0 || (playing && (look->heard & (unsigned)PAGE_HEARD_DROP));
    int snagged = page_now.snag_left != 0;
    page_now.drop_left = page_now.drop_left > passed ? page_now.drop_left - passed : 0u;
    page_now.snag_left = page_now.snag_left > passed ? page_now.snag_left - passed : 0u;
    if (!off) {
        page_now.clock += passed;
        if (!snagged) page_now.turn += passed * 23u;      // a turn in 2.9 seconds
        page_now.roll += passed * 41u;                    // 40 pixels a second
        while (page_now.roll >= (106u << 10)) page_now.roll -= 106u << 10;
    }

    int failure = look->more[2];
    page_now.wow = look->value[0] < 0 ? 0 : look->value[0];
    page_now.flutter = look->value[1] < 0 ? 0 : look->value[1];
    page_now.saturate = look->value[2] < 0 ? 0 : look->value[2];
    page_now.mix = look->value[3] < 0 ? 0 : look->value[3];
    // What crumbles the picture (the tape that crinkles, the snow) and what sets the crosses is all the snags' switch's
    // now, as the crinkles and the crackle are; the drops' switch has the drops alone, which darken the picture.
    page_now.drops = page_now.snags = look->fails == 0 || look->fails == 2 ? failure : 0;
    page_now.hiss = look->more[3];
    page_now.still = off;
    page_now.wobble = (page_sine(page_now.clock * 46u) * page_now.wow * 13 + (1 << 21)) >> 22;
    page_now.jitter = off ? 0 : (((int)(page_random() & 0xffffu) - 32768) * page_now.flutter * 13 + (1 << 23)) >> 24;
    for (int i = 0; i < (int)PAGE_COLOURS; ++i)
        page_now.pen[i] = off ? page_shade(PAGE_COLOUR[i], PAGE_OFF_SHADE) : dropped ? page_shade(PAGE_COLOUR[i], PAGE_DROP_SHADE) : PAGE_COLOUR[i];

    // The picture, and what lies over it: hiss's specks and a pop's cross.
    // A snag's jolt: the whole of it from failure 75 on, where a snag is a full one, less for the small ones below.
    page_now.jolt = !snagged ? 0 : failure >= 75 ? PAGE_SNAG_JOLT : failure >= 40 ? 2 : 1;
    switch (look->picture) {
        case PAGE_VHS: page_vhs(0); break;
        case PAGE_VHS_3: page_vhs_3(); break;
        case PAGE_PORTA: page_porta(); break;
        case PAGE_CAM: page_cam(); break;
        case PAGE_DICT: page_dict(); break;
        case PAGE_TOY: page_toy(); break;
        case PAGE_CASSETTE: page_cassette(); break;
        default: page_reel_deck(); break;
    }
    page_now.jolt = 0;
    if (!off) {
        for (int i = 0; i < (page_now.hiss >> 1); ++i) {
            unsigned r = page_random();
            page_box(140 + (int)(((r & 0xffffu) * 200u) >> 16), 24 + (int)((((r >> 16) & 255u) * 172u) >> 8), 2, 1, page_now.pen[PAGE_SPECK]);
        }
        if (page_now.pop_left == 0 && page_now.snags > 0 && (page_random() & 0xffffu) < ((unsigned)(page_now.snags * page_now.snags) * passed * 10u) >> 8) {
            unsigned r = page_random();
            page_now.pop_left = PAGE_POP_MS;
            page_now.pop_x = 150 + (int)(((r & 0xffffu) * 180u) >> 16);
            page_now.pop_y = 30 + (int)((((r >> 16) & 255u) * 160u) >> 8);
        }
        if (page_now.pop_left) {
            int x = page_now.pop_x, y = page_now.pop_y;
            page_line(x - 3, y - 3, x + 3, y + 3, page_now.pen[PAGE_INK]);
            page_line(x + 3, y - 3, x - 3, y + 3, page_now.pen[PAGE_INK]);
            page_now.pop_left = page_now.pop_left > passed ? page_now.pop_left - passed : 0u;
        }
    }

    // The four corners.
    const int* value = look->shift ? look->more : look->value;
    const char (*head)[10] = HEAD[look->shift ? 1 : 0];
    page_text(head[0], PAGE_X_LEFT, PAGE_HEAD_TOP, PAGE_COLOUR[KNOB[0]], PAGE_LEFT);
    page_number(value[0], PAGE_X_LEFT, PAGE_NUMBER_TOP, PAGE_LEFT);
    page_text(head[1], PAGE_X_LEFT, PAGE_HEAD_BOTTOM, PAGE_COLOUR[KNOB[1]], PAGE_LEFT);
    page_number(value[1], PAGE_X_LEFT, PAGE_NUMBER_BOTTOM, PAGE_LEFT);
    page_text(head[2], PAGE_X_RIGHT, PAGE_HEAD_TOP, PAGE_COLOUR[KNOB[2]], PAGE_RIGHT);
    page_number(value[2], PAGE_X_RIGHT, PAGE_NUMBER_TOP, PAGE_RIGHT);
    page_text(head[3], PAGE_X_RIGHT, PAGE_HEAD_BOTTOM, PAGE_COLOUR[KNOB[3]], PAGE_RIGHT);
    page_number(value[3], PAGE_X_RIGHT, PAGE_NUMBER_BOTTOM, PAGE_RIGHT);

    // The model's name under the picture, and which of failure's kinds are left out; `OFF` while switched off.
    char line[32];
    int n = 0;
    if (off) {
        line[n++] = 'O'; line[n++] = 'F'; line[n++] = 'F';
    } else {
        for (const char* c = look->name; *c && n < 16; ++c) line[n++] = *c;
        const char* out = LEFT_OUT[look->fails & 3];
        if (*out) { line[n++] = ' '; line[n++] = ' '; }
        for (; *out; ++out) line[n++] = *out;
    }
    line[n] = 0;
    page_text(line, PAGE_NAME_X, PAGE_NAME_Y, PAGE_COLOUR[PAGE_INK], PAGE_MIDDLE);
}
