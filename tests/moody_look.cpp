// moody's page on a computer: the pack's own painting (moody/moody_page.h) on a picture of the unit's size, with a
// stand-in for the base's paint helper that does what the base says its helper does (cover mixed part by part).
// tests/moody_look.py builds and runs it and writes the pictures.
//
//   moody_look out.rgb way does adds mix clock length speed grain amount pace sense sounds stir stirs place step since
//             depth dirt smear shift mask frames
//
// paints `frames` frames 33 ms apart and writes the last as 480 x 224 pixels of three bytes. In bursts a step begins
// every `step` frames, the last one `since` frames before the last frame, the loop's sounds one after the other
// (`stir` not 0: the last step is stirred to that).

#include <cstdio>
#include <cstdlib>

enum { WIDE = 480, TALL = 224 };
static unsigned short picture[WIDE * TALL];
static unsigned painted, covered;

static void op1f_paint_mask(void*, int x, int y, int w, int h, const unsigned char* cover, int stride, unsigned colour) {
    ++painted;
    if (w <= 0 || h <= 0 || w > 480 || h > 480 || cover == 0) return;
    covered += (unsigned)(w * h);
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

#include "../moody/moody_page.h"

int main(int argc, char** argv) {
    if (argc != 29) {
        std::fprintf(stderr, "moody_look out.rgb way does adds mix clock length speed grain amount pace sense sounds stir stirs place step since depth dirt smear shift mask sync division note gnote frames\n");
        return 2;
    }
    static const unsigned CUTS[8][8] = {                    // the mock-up's sounds, as shares of the loop in 65536ths
        { 0 }, { 0, 32768 }, { 0, 15729, 32768 }, { 0, 15729, 32768, 49807 }, { 0, 15729, 24248, 32768, 49807 },
        { 0, 15729, 24248, 32768, 41288, 49807 }, { 0, 8520, 15729, 24248, 32768, 41288, 49807 }, { 0, 8520, 15729, 24248, 32768, 41288, 49807, 57672 } };
    int n[26];
    for (int i = 0; i < 26; ++i) n[i] = std::atoi(argv[2 + i]);
    int frames = std::atoi(argv[28]);
    int sounds = n[11] < 1 ? 1 : n[11] > 8 ? 8 : n[11], step = n[15] < 1 ? 1 : n[15], since = n[16];
    PageLook look = { n[0], n[1], n[2], n[3], n[4], n[5], n[6], n[7], n[8], n[9], n[10], sounds, { 0 }, 0, 0, 0, n[13], 1, n[14],
                      n[17], n[18], n[19], n[20], n[21], 0, n[22], n[23], n[24], n[25] };
    for (int i = 0; i < 8; ++i) look.cut[i] = CUTS[sounds - 1][i];
    for (int f = 0; f < frames; ++f) {
        look.ms = 1000u + (unsigned)f * 33u;
        int to_last = frames - 1 - f - since;               // frames until the last step begins
        if (to_last >= 0 && to_last % step == 0) {
            ++look.beats;
            look.sound = (int)(look.beats % (unsigned)sounds);
            look.stir = to_last == 0 ? n[12] : 0;
        }
        for (int i = 0; i < WIDE * TALL; ++i) picture[i] = 0;
        painted = covered = 0;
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
    std::printf("%u calls of the paint helper in the last frame, over %u pixels\n", painted, covered);
    return 0;
}
