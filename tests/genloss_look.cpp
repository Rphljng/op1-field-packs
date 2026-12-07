// genloss's page on a computer: the pack's own painting (genloss/genloss_page.h) on a picture of the unit's size, with
// stand-ins for the base's paint helpers that do what the base says its helpers do (a box; cover mixed part by part).
// tests/genloss_look.py builds and runs it and writes the pictures.
//
//   genloss_look out.rgb picture wow flutter saturate mix high low failure hiss fails shift off drop snag frames
//
// paints `frames` frames 33 ms apart, the sound's word moving as a playing sound's does (with `drop`, a drop on; with
// `snag`, a snag begun before the last frame), and writes the last as 480 x 224 pixels of three bytes.

#include <cstdio>
#include <cstdlib>

enum { WIDE = 480, TALL = 224 };
static unsigned short picture[WIDE * TALL];
static unsigned painted;

static void op1f_paint_box(void*, int x, int y, int w, int h, unsigned colour) {
    ++painted;
    for (int r = y; r < y + h; ++r)
        for (int c = x; c < x + w; ++c)
            if (c >= 0 && c < WIDE && r >= 0 && r < TALL) picture[r * WIDE + c] = (unsigned short)colour;
}

static void op1f_paint_mask(void*, int x, int y, int w, int h, const unsigned char* cover, int stride, unsigned colour) {
    ++painted;
    if (w <= 0 || h <= 0 || w > 480 || h > 480 || cover == 0) return;
    for (int r = 0; r < h; ++r)
        for (int c = 0; c < w; ++c) {
            int px = x + c, py = y + r;
            if (px < 0 || px >= WIDE || py < 0 || py >= TALL) continue;
            int weight = cover[r * stride + c];
            weight += weight >> 7;
            unsigned was = picture[py * WIDE + px];
            int red = (was >> 11) & 31, green = (was >> 5) & 63, blue = was & 31;
            red += ((((int)(colour >> 11) & 31) - red) * weight) >> 8;
            green += ((((int)(colour >> 5) & 63) - green) * weight) >> 8;
            blue += (((int)colour & 31) - blue) * weight >> 8;
            picture[py * WIDE + px] = (unsigned short)((red << 11) | (green << 5) | blue);
        }
}

#include "../genloss/genloss_page.h"

int main(int argc, char** argv) {
    if (argc != 17) {
        std::fprintf(stderr, "genloss_look out.rgb picture wow flutter saturate mix high low failure hiss fails shift off drop snag frames\n");
        return 2;
    }
    static const char* NAMES[PAGE_PICTURES] = { "VHS", "VHS 3", "PORTA", "CAM", "DICT", "TOY", "CASSETTE", "REEL" };
    int n[14];
    for (int i = 0; i < 14; ++i) n[i] = std::atoi(argv[2 + i]);
    int frames = std::atoi(argv[16]);
    PageLook look = { { n[1], n[2], n[3], n[4] }, { n[5], n[6], n[7], n[8] }, n[0] & 7, NAMES[n[0] & 7], n[9], n[10], n[11], 0, 0 };
    for (int f = 0; f < frames; ++f) {
        look.ms = 1000u + (unsigned)f * 33u;
        look.heard = ((unsigned)(f * 23) << 24) | (n[12] ? 1u : 0u) | (n[13] && f == frames - 1 ? 0x100u : 0u);
        for (int i = 0; i < WIDE * TALL; ++i) picture[i] = 0;
        painted = 0;
        page_paint(picture, &look);
    }
    std::FILE* out = std::fopen(argv[1], "wb");
    if (!out) return 1;
    for (int i = 0; i < WIDE * TALL; ++i) {
        unsigned p = picture[i];
        unsigned char rgb[3] = { (unsigned char)(((p >> 11) & 31) * 255 / 31), (unsigned char)(((p >> 5) & 63) * 255 / 63), (unsigned char)((p & 31) * 255 / 31) };
        std::fwrite(rgb, 1, 3, out);
    }
    std::fclose(out);
    std::printf("%u calls of the paint helpers in the last frame\n", painted);
    return 0;
}
