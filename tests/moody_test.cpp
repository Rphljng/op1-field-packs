// Checks of moody's sound code (moody/moody_core.h) on a computer: what it must do whatever it sounds like.
//
//   c++ -std=c++11 -O2 -Wall -Werror -o moody_test tests/moody_test.cpp && ./moody_test
//   ./moody_test all        every check said with its numbers
//
// What a computer cannot say: what the stage costs on the unit, and how the unit's keys feel.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <vector>

#include "../moody/moody_core.h"

namespace {

const double FULL = 2147483648.0, PI = 3.14159265358979323846;
int checks = 0, failed = 0;
bool said = false;                                         // every check said with its numbers: moody_test all

void check(bool ok, const char* what, double got = 0.0, double wanted = 0.0) {
    ++checks;
    if (ok && said) std::printf("ok: %s (%.6g, wanted %.6g)\n", what, got, wanted);
    if (ok) return;
    ++failed;
    std::printf("FAILED: %s (got %.6g, wanted %.6g)\n", what, got, wanted);
}

int clip31(double v) {
    if (v >= 2147483647.0) return 2147483647;
    if (v <= -2147483648.0) return (int)-2147483647 - 1;
    return (int)std::lrint(v);
}

typedef std::function<double(size_t)> Wave;                // a frame's value, -1 to 1, by the frame's number since the rig's start

struct Rig {
    Moody moody;
    std::vector<int> ring;
    MoodyKnobs knobs;
    std::vector<int> in, out;                              // the left side, all that went through
    std::vector<int> out_right;
    size_t frames;

    Rig() : ring(MOODY_BYTES / 4, 0), frames(0) {
        moody = Moody();
        knobs = MoodyKnobs();
        knobs.on = 1;
        knobs.clock = 10;
        knobs.length = 100;
        knobs.speed = 5;
        knobs.mix = 100;
        knobs.presses = 0;
        knobs.down = 0;
    }
    // So many seconds of a wave through it, in blocks of 64 frames (rounded up to whole blocks).
    void run(double seconds, const Wave& wave) {
        size_t blocks = (size_t)std::ceil(seconds * 44100.0 / 64.0);
        for (size_t b = 0; b < blocks; ++b) {
            int left[64], right[64];
            for (int i = 0; i < 64; ++i) {
                left[i] = clip31(wave(frames + (size_t)i) * FULL);
                right[i] = left[i];
                in.push_back(left[i]);
            }
            moody_block(&moody, &ring[0], &knobs, left, right, 64);
            for (int i = 0; i < 64; ++i) { out.push_back(left[i]); out_right.push_back(right[i]); }
            frames += 64;
        }
    }
    void press() { ++knobs.presses; knobs.down = 1; }
    void release() { knobs.down = 0; }
    void tap(const Wave& wave) { press(); run(0.02, wave); release(); run(0.002, wave); }
};

double silence(size_t) { return 0.0; }
Wave sine(double hz, double level) { return [hz, level](size_t n) { return level * std::sin(2.0 * PI * hz * (double)n / 44100.0); }; }
// From 0.1 to 0.5 over so many seconds, from the frame `from` on.
Wave ramp(size_t from, double seconds) {
    return [from, seconds](size_t n) { return 0.1 + 0.4 * (double)(n - from) / (seconds * 44100.0); };
}

// The frames at which the loop's end goes by: the output falls under 0.03 after having been over 0.08.
std::vector<size_t> ends(const std::vector<int>& out, size_t from) {
    std::vector<size_t> at;
    bool high = false;
    for (size_t n = from; n < out.size(); ++n) {
        double v = out[n] / FULL;
        if (v > 0.08) high = true;
        else if (high && v < 0.03) { at.push_back(n); high = false; }
    }
    return at;
}

// The times a second the sound goes up through 0, between two frames.
double crossings(const std::vector<int>& out, size_t from, size_t to) {
    size_t count = 0;
    for (size_t n = from + 1; n < to; ++n) if (out[n - 1] < 0 && out[n] >= 0) ++count;
    return (double)count * 44100.0 / (double)(to - from);
}

// How loud a tone of `hz` is in the sound between two frames (its peak, of full scale).
double tone(const std::vector<int>& out, size_t from, size_t to, double hz) {
    double s = 0.0, c = 0.0;
    for (size_t n = from; n < to; ++n) {
        double w = 2.0 * PI * hz * (double)n / 44100.0, v = out[n] / FULL;
        s += v * std::sin(w);
        c += v * std::cos(w);
    }
    return 2.0 * std::sqrt(s * s + c * c) / (double)(to - from);
}

double rms(const std::vector<int>& out, size_t from, size_t to) {
    double sum = 0.0;
    for (size_t n = from; n < to; ++n) { double v = out[n] / FULL; sum += v * v; }
    return std::sqrt(sum / (double)(to - from));
}

bool same(const std::vector<int>& a, const std::vector<int>& b, size_t from, size_t to) {
    for (size_t n = from; n < to; ++n) if (a[n] != b[n]) return false;
    return true;
}

void untouched() {
    Rig off;
    off.knobs.on = 0;
    off.run(0.5, sine(440.0, 0.5));
    check(same(off.in, off.out, 0, off.out.size()), "switched off: the sound goes through to the bit");
    Rig listens;
    listens.knobs.mix = 0;
    listens.run(0.5, sine(440.0, 0.5));
    check(same(listens.in, listens.out, 0, listens.out.size()), "listening at mix 0: the sound goes through to the bit");
    {   // The sound's share holds while it only listens: a half at 50, none at 100; and all again once it is off.
        Rig half, none;
        half.knobs.mix = 50;
        half.run(0.5, sine(440.0, 0.5));
        none.run(0.5, sine(440.0, 0.5));
        double h = tone(half.out, 4410, 22050, 440.0), n = rms(none.out, 4410, 22050);
        check(std::fabs(h - 0.25) < 0.003 && n == 0.0, "listening at mix 50: half the sound; at 100: none", h, 0.25);
        half.knobs.on = 0;
        half.run(0.3, sine(440.0, 0.5));
        check(same(half.in, half.out, half.frames - 8820, half.frames), "switched off again: the sound goes through to the bit");
        double jump = 0.0;
        for (size_t i = 1; i < half.out.size(); ++i) jump = std::fmax(jump, std::fabs((half.out[i] - (double)half.out[i - 1]) / FULL));
        check(jump < 0.04, "switched on and off at mix 50: the sound's share moves, no jump", jump, 0.04);
    }
    check(listens.moody.state == (u32)MOODY_LISTENS && listens.moody.filled > 30000u, "listening: the ring fills", listens.moody.filled, 32768);
    Rig dry;
    dry.knobs.mix = 0;
    dry.run(1.2, sine(440.0, 0.5));
    dry.tap(sine(440.0, 0.5));
    dry.run(0.5, sine(440.0, 0.5));
    check(dry.moody.state == (u32)MOODY_PLAYS, "a press while it listens: the loop plays");
    check(same(dry.in, dry.out, 0, dry.out.size()), "mix 0: the sound goes through to the bit while the loop plays");
}

void loop_times() {
    for (int clock = 0; clock < MOODY_CLOCKS; ++clock) {
        double wanted = 64000.0 / (double)MOODY_CLOCK_HZ[clock];                  // seconds, as the pedal's manual says
        Rig rig;
        rig.knobs.clock = clock;
        double heard = wanted * 1.1;
        rig.run(heard, ramp(0, heard));
        size_t from = rig.frames;
        rig.tap(silence);
        rig.run(wanted * 2.3, silence);
        std::vector<size_t> at = ends(rig.out, from);
        char what[96];
        std::snprintf(what, sizeof what, "clock %u Hz: the whole loop takes 64000 / clock seconds", MOODY_CLOCK_HZ[clock]);
        double got = at.size() >= 2 ? (double)(at[1] - at[0]) / 44100.0 : 0.0;
        check(at.size() >= 2 && std::fabs(got - wanted) < wanted * 0.002 + 0.001, what, got, wanted);
        std::snprintf(what, sizeof what, "clock %u Hz: the loop plays what was heard last, oldest first", MOODY_CLOCK_HZ[clock]);
        size_t middle = at.size() >= 2 ? (at[0] + at[1]) / 2 : 0;
        // In the loop's middle the ramp stands where it stood half a loop before the press: 0.1 + 0.4 x (1.1 - 0.5) / 1.1.
        double there = at.size() >= 2 ? rig.out[middle] / FULL : 0.0, should = 0.1 + 0.4 * 0.6 / 1.1;
        check(std::fabs(there - should) < 0.01, what, there, should);
    }
}

void pitches() {
    struct Case { int clock, speed; double hz; const char* what; };
    const Case cases[] = {
        { 10, 5, 440.0, "made and played at 64000 Hz: the same pitch" },
        { 9, 5, 330.0, "played at 48000 Hz: a fourth lower" },
        { 8, 5, 220.0, "played at 32000 Hz: an octave lower" },
        { 6, 5, 110.0, "played at 16000 Hz: two octaves lower" },
        { 10, 6, 880.0, "speed 2: an octave higher" },
        { 10, 7, 1760.0, "speed 4: two octaves higher" },
        { 10, 4, 220.0, "speed a half: an octave lower" },
        { 10, 2, 440.0, "backward at 1: the same pitch" },
        { 10, 0, 1760.0, "backward at 4: two octaves higher" },
        { 10, 3, 220.0, "backward at a half: an octave lower" },
    };
    for (size_t c = 0; c < sizeof cases / sizeof cases[0]; ++c) {
        Rig rig;
        rig.run(1.2, sine(440.0, 0.4));
        rig.tap(silence);
        rig.knobs.clock = cases[c].clock;
        rig.knobs.speed = cases[c].speed;
        rig.run(0.3, silence);                             // the head comes to its speed
        size_t from = rig.frames;
        rig.run(0.5, silence);
        // Away from the loop's ends, where the 440 Hz do not meet: whole stretches of the tone only.
        double got = crossings(rig.out, from, rig.frames);
        check(std::fabs(got - cases[c].hz) < cases[c].hz * 0.02 + 6.0, cases[c].what, got, cases[c].hz);
    }
    // Backward: the ramp falls.
    Rig back;
    back.run(1.1, ramp(0, 1.1));
    back.tap(silence);
    back.knobs.speed = 2;
    back.run(0.4, silence);
    size_t a = back.frames;
    back.run(0.2, silence);
    check(back.out[back.frames - 1] < back.out[a] - (int)(0.02 * FULL), "backward: what was heard later comes first",
          back.out[back.frames - 1] / FULL, back.out[a] / FULL);
}

void lengths() {
    const int length[] = { 100, 87, 50, 18, 0 };
    const double part[] = { 1.0, 0.7569, 0.25, 0.0324, 1.0 / 1024.0 };
    for (int i = 0; i < 5; ++i) {
        Rig rig;
        rig.run(1.1, ramp(0, 1.1));
        rig.knobs.length = length[i];
        size_t from = rig.frames;
        rig.tap(silence);
        rig.run(2.3 * part[i] + 0.1, silence);
        char what[64];
        std::snprintf(what, sizeof what, "length %d: that part of the loop", length[i]);
        if (i == 4) {                                      // too short for its ends to be told apart: its slots are counted
            check(rig.moody.length == 64u, what, rig.moody.length, 64);
            continue;
        }
        std::vector<size_t> at = ends(rig.out, from);
        double got = at.size() >= 2 ? (double)(at[1] - at[0]) / 44100.0 : 0.0;
        check(at.size() >= 2 && std::fabs(got - part[i]) < part[i] * 0.003 + 0.0005, what, got, part[i]);
    }
    // Switched on for half a second only: the loop is that half second.
    Rig brief;
    brief.run(0.5, ramp(0, 0.5));
    size_t from = brief.frames;
    brief.tap(silence);
    brief.run(1.3, silence);
    std::vector<size_t> at = ends(brief.out, from);
    double got = at.size() >= 2 ? (double)(at[1] - at[0]) / 44100.0 : 0.0;
    check(at.size() >= 2 && std::fabs(got - 0.5) < 0.005, "half a second after it was switched on: a loop of half a second", got, 0.5);
}

void clean() {
    // A tone made and played at the highest clock comes back as itself: what is not the tone is far under it.
    Rig rig;
    rig.run(1.2, sine(1000.0, 0.5));
    rig.tap(silence);
    rig.run(0.2, silence);
    size_t from = rig.frames;
    rig.run(0.5, silence);
    size_t to = from + 22050;                              // five hundred whole turns of the tone
    double level = tone(rig.out, from, to, 1000.0);
    double all = rms(rig.out, from, to) * std::sqrt(2.0);
    double rest = std::sqrt(std::fabs(all * all - level * level));
    check(std::fabs(level - 0.5) < 0.02, "1 kHz at 64000 Hz: as loud as it went in", level, 0.5);
    check(rest < level * 0.005, "1 kHz at 64000 Hz: what is not the tone is 46 dB under it or more", 20.0 * std::log10(rest / level), -46.0);
    // At the lowest clock it is dull: 3 kHz is nearly gone, 200 Hz is there.
    Rig low;
    low.knobs.clock = 0;
    low.run(33.0, [](size_t n) { return 0.25 * std::sin(2.0 * PI * 200.0 * n / 44100.0) + 0.25 * std::sin(2.0 * PI * 3000.0 * n / 44100.0); });
    low.tap(silence);
    low.run(0.5, silence);
    from = low.frames;
    low.run(1.0, silence);
    double deep = tone(low.out, from, low.frames, 200.0), high = tone(low.out, from, low.frames, 3000.0);
    check(deep > 0.15, "200 Hz at 2000 Hz: there", deep, 0.25);
    check(high < 0.03, "3 kHz at 2000 Hz: nearly gone", high, 0.0);
}

void adding() {
    Rig rig;
    rig.run(1.2, sine(440.0, 0.25));
    rig.tap(silence);
    rig.run(1.0, silence);
    size_t from = rig.frames;
    rig.run(0.5, silence);
    check(tone(rig.out, from, rig.frames, 440.0) > 0.2, "before adding: the loop's own tone", tone(rig.out, from, rig.frames, 440.0), 0.25);
    check(tone(rig.out, from, rig.frames, 660.0) < 0.01, "before adding: no other tone", tone(rig.out, from, rig.frames, 660.0), 0.0);
    rig.press();
    rig.run(1.5, sine(660.0, 0.25));                       // held: more than a quarter of a second
    check(rig.moody.dub == 1u, "the knob held while the loop plays: it adds");
    rig.release();
    rig.run(0.3, silence);
    check(rig.moody.state == (u32)MOODY_PLAYS && rig.moody.dub == 0u, "let go after a long hold: the loop plays on");
    from = rig.frames;
    rig.run(0.5, silence);
    double first = tone(rig.out, from, rig.frames, 440.0), second = tone(rig.out, from, rig.frames, 660.0);
    check(first > 0.2, "after adding: the loop's own tone is still there", first, 0.25);
    check(second > 0.2, "after adding: the added tone is in the loop", second, 0.25);

    // At double speed what is added is an octave lower at the single.
    Rig fast;
    fast.run(1.2, silence);
    fast.tap(silence);
    fast.knobs.speed = 6;
    fast.run(0.3, silence);
    fast.press();
    fast.run(0.8, sine(880.0, 0.25));
    fast.release();
    fast.knobs.speed = 5;
    fast.run(0.3, silence);
    from = fast.frames;
    fast.run(1.0, silence);
    check(tone(fast.out, from, fast.frames, 440.0) > 0.1, "added at double speed, played at the single: an octave lower",
          tone(fast.out, from, fast.frames, 440.0), 0.25);

    // Backward too.
    Rig back;
    back.run(1.2, silence);
    back.tap(silence);
    back.knobs.speed = 2;
    back.run(0.3, silence);
    back.press();
    back.run(1.2, sine(550.0, 0.25));
    back.release();
    back.run(0.3, silence);
    from = back.frames;
    back.run(0.5, silence);
    check(tone(back.out, from, back.frames, 550.0) > 0.2, "added while it plays backward: in the loop", tone(back.out, from, back.frames, 550.0), 0.25);
}

void taps() {
    Rig rig;
    rig.run(1.2, sine(440.0, 0.4));
    rig.tap(silence);
    rig.run(0.5, silence);
    check(rms(rig.out, rig.frames - 4410, rig.frames) > 0.2, "the loop is heard", rms(rig.out, rig.frames - 4410, rig.frames), 0.28);
    rig.tap(silence);                                      // a tap while it plays: it listens again
    check(rig.moody.state == (u32)MOODY_LISTENS, "a tap while the loop plays: it listens again");
    rig.run(0.02, silence);
    size_t from = rig.frames;
    rig.run(0.3, sine(300.0, 0.3));
    check(rms(rig.out, from, rig.frames) == 0.0, "listening again: the loop is gone within 20 ms (at mix 100 nothing is heard then)");
    // What it then plays: the old loop's later part, and what it heard since, at the end.
    rig.tap(silence);
    rig.run(0.55, silence);
    size_t a = rig.frames;
    rig.run(0.08, silence);
    check(crossings(rig.out, a, rig.frames) > 400.0, "after listening again: the old loop's later part comes first", crossings(rig.out, a, rig.frames), 440.0);
    rig.run(0.12, silence);
    a = rig.frames;
    rig.run(0.1, silence);
    check(std::fabs(crossings(rig.out, a, rig.frames) - 300.0) < 20.0, "after listening again: what it heard since comes last", crossings(rig.out, a, rig.frames), 300.0);

    // Switched off while the loop plays: gone within 10 ms, and then to the bit.
    Rig off;
    off.run(1.2, sine(440.0, 0.4));
    off.tap(silence);
    off.run(0.3, silence);
    off.knobs.on = 0;
    off.run(0.01, silence);
    from = off.frames;
    off.run(0.2, sine(200.0, 0.3));
    check(same(off.in, off.out, from, off.frames), "switched off while the loop plays: gone within 10 ms");
    off.press();                                           // a press while it is off is none
    off.run(0.05, silence);
    off.release();
    off.knobs.on = 1;
    off.run(0.3, silence);
    check(off.moody.state == (u32)MOODY_LISTENS, "a press while it was off: none");
}

// The mix: a loop of 500 Hz at 0.3 plays, 300 Hz at 0.3 is played beside it.
void mixes() {
    struct Case { int mix; double loop, sound; };
    const Case cases[] = { { 0, 0.0, 1.0 }, { 20, 0.2, 0.8 }, { 50, 0.5, 0.5 }, { 70, 0.7, 0.3 }, { 100, 1.0, 0.0 } };
    for (size_t c = 0; c < sizeof cases / sizeof cases[0]; ++c) {
        Rig rig;
        rig.knobs.mix = cases[c].mix;
        rig.run(1.2, sine(500.0, 0.3));
        rig.tap(silence);
        rig.run(1.5, sine(300.0, 0.3));
        size_t from = rig.frames - 44100 + 4410, to = from + 22050;
        double loop = tone(rig.out, from, to, 500.0) / 0.3, sound = tone(rig.out, from, to, 300.0) / 0.3;
        char what[96];
        std::snprintf(what, sizeof what, "mix %d: the loop's share is the mix", cases[c].mix);
        check(std::fabs(loop - cases[c].loop) < 0.012, what, loop, cases[c].loop);
        std::snprintf(what, sizeof what, "mix %d: the sound's share is what is left of one", cases[c].mix);
        check(std::fabs(sound - cases[c].sound) < 0.012, what, sound, cases[c].sound);
    }
}

// The block as the loop's share alone, and the sound's share said: put together they are the block as a whole.
void apart() {
    Rig whole, split;
    Rig* both[2] = { &whole, &split };
    Wave played = sine(300.0, 0.3);
    for (int r = 0; r < 2; ++r) {
        Rig& rig = *both[r];
        rig.knobs.mix = 40;
        rig.knobs.apart = (u32)r;
        rig.run(1.2, sine(500.0, 0.3));
        rig.tap(played);
        rig.run(1.0, played);
    }
    size_t from = split.frames - 22050;
    double loop = tone(split.out, from, split.frames, 500.0) / 0.3, sound = tone(split.out, from, split.frames, 300.0) / 0.3;
    check(std::fabs(loop - 0.4) < 0.01 && sound < 0.002, "apart: the block is the loop's share alone", loop, 0.4);
    check(std::abs((int)split.moody.cut - 13107) <= 1, "apart: the sound is to be taken down by the mix", split.moody.cut, 13107);
    double off = 0.0;
    for (size_t n = from; n < split.frames; ++n) {
        double sum = split.out[n] / FULL + (split.in[n] / FULL) * (1.0 - split.moody.cut / 32768.0);
        off = std::fmax(off, std::fabs(sum - whole.out[n] / FULL));
    }
    check(off < 0.0005, "apart: put together again it is the block as a whole", off, 0.0);
    Rig idle;
    idle.knobs.on = 0;
    idle.knobs.apart = 1;
    idle.run(0.1, played);
    check(rms(idle.out, 0, idle.frames) == 0.0 && idle.moody.cut == 0, "apart and switched off: nothing of a loop, the sound all its own");
}

// The part that is played, moved through the whole loop.
void places() {
    // A loop of a second: its first half 300 Hz, its second 700 Hz. A quarter of it is played (length 50).
    Wave halves = [](size_t n) { return 0.3 * std::sin(2.0 * PI * (n < 8828 + 22050 ? 300.0 : 700.0) * (double)n / 44100.0); };
    Rig rig;
    rig.run(1.2, halves);
    rig.tap(silence);
    rig.knobs.length = 50;
    rig.run(0.6, silence);
    double low = tone(rig.out, rig.frames - 11025, rig.frames, 300.0), high = tone(rig.out, rig.frames - 11025, rig.frames, 700.0);
    check(low > 0.25 && high < 0.03 && rig.moody.offset == 0u, "place 0: the part is at the loop's start", low, 0.3);
    rig.knobs.place = 100;
    rig.run(0.6, silence);
    low = tone(rig.out, rig.frames - 11025, rig.frames, 300.0), high = tone(rig.out, rig.frames - 11025, rig.frames, 700.0);
    check(high > 0.25 && low < 0.03 && rig.moody.offset == rig.moody.span - rig.moody.length, "place 100: the part is at the loop's end", high, 0.3);
    check(std::fabs((double)rig.moody.length / rig.moody.span - 0.25) < 0.001, "the part as long as it was", rig.moody.length, rig.moody.span / 4);
    // Moved a little while it plays: the head stays on its sound, so the sound does not jump.
    Rig slid;
    slid.run(1.2, sine(440.0, 0.3));
    slid.tap(silence);
    slid.knobs.length = 71;                                // a half
    slid.run(0.3, silence);
    size_t from = slid.frames;
    for (int place = 1; place <= 30; ++place) {
        slid.knobs.place = place;
        slid.run(0.011, silence);
        bool inside = slid.moody.at >= 0 && slid.moody.at < (int)slid.moody.length;
        if (!inside) { check(false, "moved while it plays: the head stays in the part"); break; }
    }
    double jump = 0.0, slope = 0.3 * 2.0 * PI * 440.0 / 44100.0;
    size_t jumps = 0;
    for (size_t n = from; n < slid.frames; ++n) {
        double d = std::fabs((slid.out[n] - (double)slid.out[n - 1]) / FULL);
        jump = std::fmax(jump, d);
        if (d > slope * 1.5) ++jumps;
    }
    check(jumps <= 2, "moved a little while it plays: the sound goes on, but where the head left the part", (double)jumps, 0.0);
    // Listening again after the part was moved: the whole loop is there again, from its own start.
    rig.tap(silence);
    rig.run(0.3, silence);
    rig.knobs.length = 100;
    rig.tap(silence);
    rig.run(0.1, silence);
    check(rig.moody.offset == 0u && rig.moody.length == rig.moody.span, "all of the loop: no room to move the part in", rig.moody.offset, 0);
}

void held_full() {
    // The loudest sound there is, in the loop and beside it, and added to itself: held at full scale, never wrapped.
    Rig rig;
    rig.knobs.mix = 50;
    Wave most = [](size_t) { return 1.0; };
    rig.run(1.2, most);
    rig.tap(most);
    rig.run(0.5, most);
    rig.press();
    rig.run(2.5, most);
    rig.release();
    rig.run(1.5, most);
    bool never_under = true;
    for (size_t n = 0; n < rig.out.size(); ++n) if (rig.out[n] < 0 || rig.out_right[n] < 0) never_under = false;
    check(never_under, "full scale in the loop, beside it and added to it: never wrapped to the other side");
    check(rig.out[rig.frames - 20000] > 2147400000, "full scale in the loop and beside it: together full scale", rig.out[rig.frames - 20000], 2147483647);
    Wave least = [](size_t) { return -1.0; };
    Rig under;
    under.knobs.mix = 50;
    under.run(1.2, least);
    under.tap(least);
    under.press();
    under.run(2.5, least);
    under.release();
    under.run(1.5, least);
    bool never_over = true;
    for (size_t n = 0; n < under.out.size(); ++n) if (under.out[n] > 0) never_over = false;
    check(never_over, "the other full scale: never wrapped either");
}

void smooth_moves() {
    // A new speed or clock while a low tone loops: no jump in the sound larger than the tone's own steepest slope
    // at the quickest speed, with room.
    Rig rig;
    rig.run(1.2, sine(110.0, 0.4));
    rig.tap(silence);
    rig.run(0.3, silence);
    size_t from = rig.frames;
    for (int speed = 0; speed < MOODY_SPEEDS; ++speed) { rig.knobs.speed = speed; rig.run(0.25, silence); }
    for (int clock = 10; clock >= 4; --clock) { rig.knobs.clock = clock; rig.run(0.25, silence); }
    double most = 0.0;
    for (size_t n = from + 1; n < rig.frames; ++n) most = std::fmax(most, std::fabs((rig.out[n] - (double)rig.out[n - 1]) / FULL));
    double slope = 0.4 * 2.0 * PI * 110.0 * 4.0 / 44100.0;                      // at four times the speed
    check(most < slope * 3.0, "speeds and clocks changed while it plays: no jump in the sound", most, slope * 3.0);
}

// ---------------------------------------------------------------- stretched (the grains)

// The tone that is loudest in the sound between two frames, looked for from 60 to 2000 Hz in steps of 2.
double loudest(const std::vector<int>& out, size_t from, size_t to) {
    double best = 0.0, at = 0.0;
    for (double hz = 60.0; hz <= 2000.0; hz += 2.0) {
        double level = tone(out, from, to, hz);
        if (level > best) { best = level; at = hz; }
    }
    return at;
}

// Three tones that do not fit each other, 0.3 together at the most: no two grains of it are alike.
double chord(size_t n) {
    double t = (double)n / 44100.0;
    return 0.1 * (std::sin(2.0 * PI * 311.0 * t) + std::sin(2.0 * PI * 487.3 * t) + std::sin(2.0 * PI * 733.9 * t));
}

// Where the stretch's head stands, in slots and parts of one.
double head_of(const Rig& rig) { return (double)rig.moody.stretch_at + (double)rig.moody.stretch_part / 65536.0; }

void stretched() {
    {
        bool rises = true;
        for (int g = 2; g <= 100; g += 2) if (moody_grain(11025u, g) < moody_grain(11025u, g - 2) || moody_grain(352845u, g) < moody_grain(352845u, g - 2)) rises = false;
        check(rises && moody_grain(11025u, 0) >= 2048u && moody_grain(11025u, 0) < 2300u && moody_grain(11025u, 100) >= 11000u && moody_grain(11025u, 100) <= 11025u && moody_grain(1000u, 60) == 2048u
              && moody_grain(352845u, 100) >= 352000u && moody_grain(352845u, 0) < 2300u,
              "a grain lasts 46 ms up to a quarter of the loop", moody_grain(11025u, 50), std::sqrt(2048.0 * 11025.0));
    }
    check(moody_amount(50) == 32768 && moody_amount(-50) == -32768 && moody_amount(0) == 0 && std::abs(moody_amount(30) - 16384) < 700 && moody_amount(-7) == -moody_amount(7),
          "the amount: all at the end, none in the middle, a half at 0.6 of the way", moody_amount(30), 16384);
    {   // At an amount of all the loop is the loop: as long, and the same sound but for the last bits.
        Rig plain, all;
        Rig* both[2] = { &plain, &all };
        for (int r = 0; r < 2; ++r) {
            both[r]->run(1.2, chord);
            both[r]->tap(silence);
            both[r]->run(0.3, silence);
            both[r]->knobs.way = r;
            both[r]->knobs.grain = 50;
            both[r]->knobs.amount = 50;
            both[r]->run(2.5, silence);
        }
        double off = 0.0;
        for (size_t n = 0; n < plain.out.size(); ++n) off = std::fmax(off, std::fabs((plain.out[n] - (double)all.out[n]) / FULL));
        check(off < 0.002, "stretched at an amount of all: the loop as it is", off, 0.0);
    }
    // A loop of a second of 440 Hz, stretched: the pitch stays, and the head goes at the amount's share of the speed.
    struct Case { int grain, amount; const char* what; };
    const Case cases[] = {
        { 50, 30, "the amount at 0.6 of the way: half the speed, the pitch as it was" },
        { 50, 15, "the amount at 0.3 of the way: a fifth of the speed, the pitch as it was" },
        { 50, 0, "the amount at none: the head stands, the pitch as it was" },
        { 50, -30, "the amount at 0.6 of the way back: backward at half the speed, the pitch as it was" },
        { 50, -50, "the amount at all of the way back: backward at the speed, the pitch as it was" },
        { 100, 20, "the longest grains: the pitch as it was" },
        { 0, 20, "the shortest grains: the pitch as it was" },
    };
    for (size_t c = 0; c < sizeof cases / sizeof cases[0]; ++c) {
        Rig rig;
        rig.run(1.2, sine(440.0, 0.4));
        rig.tap(silence);
        rig.run(0.3, silence);
        rig.knobs.way = MOODY_STRETCH;
        rig.knobs.grain = cases[c].grain;
        rig.knobs.amount = cases[c].amount;
        rig.run(0.2, silence);
        double began = head_of(rig);
        size_t from = rig.frames;
        rig.run(0.25, silence);
        double went = head_of(rig) - began, wanted = moody_amount(cases[c].amount) / 32768.0 * 65536.0 * (double)(rig.frames - from) / 44100.0;
        if (went > 32768.0) went -= 65536.0;
        if (went < -32768.0) went += 65536.0;
        rig.run(0.5, silence);
        double got = loudest(rig.out, from, rig.frames);
        check(std::fabs(got - 440.0) <= 26.0 && std::fabs(went - wanted) < 40.0, cases[c].what, got, 440.0);
        double loud = rms(rig.out, from, rig.frames) / (0.4 / std::sqrt(2.0));
        check(loud > 0.4 && loud < 1.3, "stretched: about as loud as the loop", loud, 1.0);
    }
    {   // Sounds that are not alike from grain to grain: as loud stretched as plain.
        for (int amount = -50; amount <= 40; amount += 30) {
            Rig rig;
            rig.run(1.2, chord);
            rig.tap(silence);
            rig.run(0.3, silence);
            size_t a = rig.frames;
            rig.run(1.0, silence);
            double plain = rms(rig.out, a, rig.frames);
            rig.knobs.way = MOODY_STRETCH;
            rig.knobs.grain = 40;
            rig.knobs.amount = amount;
            rig.run(0.3, silence);
            a = rig.frames;
            rig.run(2.0, silence);
            double loud = rms(rig.out, a, rig.frames) / plain;
            // (Backward at the full speed two grains are always one grain's length apart in the loop: tones can
            // meet against each other there, so more room.)
            check(loud > (amount == -50 ? 0.6 : 0.8) && loud < 1.25, "stretched, grains that are not alike: about as loud as the loop", loud, 1.0);
        }
    }
    {   // Backward: the grains come in backward order, each read forward. A wave that rises slowly and falls at once
        // still rises slowly.
        Wave saw = [](size_t n) { return 0.3 * (2.0 * std::fmod((double)n * 100.0 / 44100.0, 1.0) - 1.0); };
        Rig rig;
        rig.run(1.2, saw);
        rig.tap(silence);
        rig.knobs.way = MOODY_STRETCH;
        rig.knobs.grain = 80;
        rig.knobs.amount = -50;
        rig.run(0.3, silence);
        size_t from = rig.frames, rises = 0;
        rig.run(0.4, silence);
        for (size_t n = from + 1; n < rig.frames; ++n) if (rig.out[n] > rig.out[n - 1]) ++rises;
        double share = (double)rises / (double)(rig.frames - from - 1);
        check(share > 0.8, "backward: every grain is still read forward", share, 0.8);
    }
    {   // Stretched and back, and every knob of it turned, while a low tone loops: no jump in the sound.
        Rig rig;
        rig.run(1.2, sine(110.0, 0.4));
        rig.tap(silence);
        rig.run(0.3, silence);
        size_t from = rig.frames;
        rig.knobs.way = MOODY_STRETCH;
        rig.knobs.grain = 50;
        for (int amount = 50; amount >= -50; amount -= 5) { rig.knobs.amount = amount; rig.run(0.15, silence); }
        for (int grain = 0; grain <= 100; grain += 10) { rig.knobs.grain = grain; rig.run(0.15, silence); }
        for (int clock = 10; clock >= 4; --clock) { rig.knobs.clock = clock; rig.run(0.2, silence); }
        rig.knobs.clock = 10;
        rig.knobs.amount = 10;
        rig.run(0.3, silence);
        rig.knobs.way = MOODY_TAPE;
        rig.run(0.3, silence);
        rig.knobs.way = MOODY_STRETCH;
        rig.run(0.3, silence);
        rig.knobs.way = MOODY_TAPE;
        rig.run(0.3, silence);
        double most = 0.0, top = 0.0;
        for (size_t n = from + 1; n < rig.frames; ++n) {
            most = std::fmax(most, std::fabs((rig.out[n] - (double)rig.out[n - 1]) / FULL));
            top = std::fmax(top, std::fabs(rig.out[n] / FULL));
        }
        double slope = 0.4 * 2.0 * PI * 110.0 * 4.0 / 44100.0;
        check(most < slope * 3.0 && top < 0.62, "stretched and back, its knobs turned, while it plays: no jump in the sound", most, slope * 3.0);
        check(rig.moody.grain_gain == 0, "back from stretched: the grains are gone", rig.moody.grain_gain, 0);
        // The loop made shorter and longer under the grains, at every amount: they stay in the loop.
        rig.knobs.way = MOODY_STRETCH;
        from = rig.frames;
        for (int amount = -50; amount <= 50; amount += 20) {
            rig.knobs.amount = amount;
            for (int length = 100; length >= 0; length -= 10) { rig.knobs.length = length; rig.knobs.grain = length; rig.run(0.05, silence); }
            for (int length = 0; length <= 100; length += 20) { rig.knobs.length = length; rig.knobs.grain = 100 - length; rig.run(0.05, silence); }
        }
        top = 0.0;
        bool inside = rig.moody.grain_at[0] >= 0 && rig.moody.grain_at[1] >= 0 && (u32)rig.moody.grain_at[0] < rig.moody.length && (u32)rig.moody.grain_at[1] < rig.moody.length
                   && rig.moody.stretch_at >= 0 && (u32)rig.moody.stretch_at < rig.moody.length;
        for (size_t n = from; n < rig.frames; ++n) top = std::fmax(top, std::fabs(rig.out[n] / FULL));
        check(inside && top < 0.62, "the loop made shorter and longer under the grains: they stay in it", top, 0.62);
    }
    {   // Back from stretched the loop goes on where the stretch's head stood.
        Rig rig;
        rig.run(1.2, sine(440.0, 0.4));
        rig.tap(silence);
        rig.knobs.way = MOODY_STRETCH;
        rig.knobs.amount = 0;
        rig.run(1.3, silence);
        int stood = rig.moody.stretch_at;
        rig.knobs.way = MOODY_TAPE;
        rig.run(0.0015, silence);
        check(std::abs(rig.moody.at - stood) < 200, "back from stretched: the tape's head is where the stretch's stood", rig.moody.at, stood);
    }
    {   // Added to while the head stands: it lands along the tape, as it is played, and not in one place.
        Rig rig;
        rig.run(1.2, silence);
        rig.tap(silence);
        rig.knobs.way = MOODY_STRETCH;
        rig.knobs.amount = 0;
        rig.run(0.2, silence);
        rig.press();
        rig.run(0.5, sine(880.0, 0.3));
        rig.release();
        rig.run(0.1, silence);
        size_t filled = 0;
        double top = 0.0;
        for (size_t s = 0; s < (size_t)MOODY_SLOTS; ++s) {
            double v = std::fabs(rig.ring[s] / FULL);
            if (v > 0.05) ++filled;
            top = std::fmax(top, v);
        }
        check(filled > 20000 && filled < 34000 && top < 0.32, "added to while the head stands: half a second of it lies along the loop", (double)filled, 32768.0 * 0.9);
    }
}

// ---------------------------------------------------------------- in bursts (the loop's sounds as a pattern)

// The second before the tap at frame 52928 (the loop): four tones, each 1000 frames into a quarter of it and 4000
// frames long (the last 300 going down), 300 Hz at 0.4, 440 at 0.2, 620 at 0.3, 880 at 0.1.
const double HIT_HZ[4] = { 300.0, 440.0, 620.0, 880.0 }, HIT_LEVEL[4] = { 0.4, 0.2, 0.3, 0.1 };
const size_t LOOP_FROM = 8828, HIT_IN = 1000, HIT_LONG = 4000;
double hits(size_t n) {
    if (n < LOOP_FROM || n >= LOOP_FROM + 44100) return 0.0;
    size_t in = (n - LOOP_FROM) % 11025, which = (n - LOOP_FROM) / 11025;
    if (in < HIT_IN || in >= HIT_IN + HIT_LONG) return 0.0;
    double left = (double)(HIT_IN + HIT_LONG - in) / 300.0;   // down to nothing over its last 300 frames
    return HIT_LEVEL[which] * (left < 1.0 ? left : 1.0) * std::sin(2.0 * PI * HIT_HZ[which] * (double)(in - HIT_IN) / 44100.0);
}
// A tone of so many frames from a frame on, the last 300 going down.
double hit(size_t n, size_t from, size_t frames, double hz, double level) {
    if (n < from || n >= from + frames) return 0.0;
    double left = (double)(from + frames - n) / 300.0;
    return level * (left < 1.0 ? left : 1.0) * std::sin(2.0 * PI * hz * (double)(n - from) / 44100.0);
}

// A rig with a loop of the second before the tap playing, in bursts from the frame the tap ended at.
struct Bursts : Rig {
    size_t from;
    Bursts(int pace, int sense, const Wave& loop = hits) {
        run(1.2, loop);
        tap(silence);
        knobs.way = MOODY_BURST;
        knobs.pace = pace;
        knobs.sense = sense;
        from = frames;
    }
    // How loud each of the four tones is in a stretch of the sound.
    void heard(size_t a, size_t b, double* level) const { for (int h = 0; h < 4; ++h) level[h] = tone(out, a, b, HIT_HZ[h]) / HIT_LEVEL[h]; }
    // The one of the four tones that is heard there and no other: 0 to 3, or -1.
    int which(size_t a, size_t b) const {
        double level[4];
        heard(a, b, level);
        int found = -1;
        for (int h = 0; h < 4; ++h) {
            if (level[h] > 0.8 && level[h] < 1.1) { if (found >= 0) return -1; found = h; }
            else if (level[h] > 0.12) return -1;
        }
        return found;
    }
    // Where a sound of the loop was found, in frames from the loop's start.
    double place(u32 s) const { return moody.burst_at[s] / 65536.0 * 44100.0; }
};

void bursts() {
    {   // What is found in the loop.
        Bursts rig(50, 0);
        rig.run(1.0, silence);
        bool found = rig.moody.burst_count == 4u;
        double worst = 0.0;
        for (int h = 0; h < 4 && found; ++h) {
            double at = rig.place((u32)h), wanted = (double)(h * 11025 + HIT_IN);
            worst = std::fmax(worst, std::fabs(at - wanted));
            if (at > wanted + 12.0 || at < wanted - 2.0) found = false;
        }
        check(found, "in bursts: four tones are four sounds, each from its beginning to a quarter of a thousandth of a second", worst, 0.0);
        check(std::fabs(rig.moody.burst_peak / (FULL / 2.0) - 0.4) < 0.01, "and the loop's loudest frame is known", rig.moody.burst_peak / (FULL / 2.0), 0.4);
    }
    {   // The pace at 50: a step is an eighth of the loop's time, and the sounds follow each other on the steps.
        Bursts rig(50, 0);
        rig.run(3.0, silence);
        double step = 44100.0 / 8.0;
        bool right = true, quiet = true;
        int first = -1;
        for (size_t s = 8; s < 24; ++s) {                 // from the second on: the loop has been looked through
            size_t a = rig.from + (size_t)(s * step);
            int which = rig.which(a + 300, a + 300 + 3528);
            if (first < 0) first = which;
            if (which < 0 || which != ((first + (int)(s - 8)) & 3)) right = false;
            if (rms(rig.out, a + 4500, a + 5400) > 0.0005) quiet = false;
        }
        check(right, "the pace at 50: each step of an eighth plays the loop's next sound, as loud as it is in the loop", first, 0.0);
        check(quiet, "and a sound that is over leaves the rest of its step quiet");
        double top = 0.0, jump = 0.0;
        for (size_t n = rig.from; n < rig.out.size(); ++n) {
            top = std::fmax(top, std::fabs(rig.out[n] / FULL));
            jump = std::fmax(jump, std::fabs((rig.out[n] - (double)rig.out[n - 1]) / FULL));
        }
        check(top < 0.42 && jump < 0.03, "no louder than the loop, and no jump in it", jump, 0.03);
    }
    {   // The pace, by even steps of size: 25 more is twice as fast, any step between lies between; the pitch stays.
        const int pace[5] = { 0, 25, 60, 75, 100 };
        for (int c = 0; c < 5; ++c) {
            Bursts rig(pace[c], 0);
            double step = 44100.0 / 8.0 * std::pow(2.0, (50 - pace[c]) / 25.0);
            rig.run(1.0 + 10.0 * step / 44100.0, silence);
            size_t from = (size_t)std::ceil(44100.0 / step), window = (size_t)std::fmin(3528.0, step - 600.0);
            bool right = true;
            int first = -1;
            for (size_t s = from; s < from + 8; ++s) {
                size_t a = rig.from + (size_t)(s * step);
                double level[4];
                rig.heard(a + 300, a + 300 + window, level);
                int which = 0;
                for (int h = 1; h < 4; ++h) if (level[h] > level[which]) which = h;
                if (first < 0) first = which;
                if (level[which] < 0.7 || level[which] > 1.2 || which != ((first + (int)(s - from)) & 3)) right = false;
            }
            check(right, "the pace: the steps as long as it says, each with the loop's next sound at its own pitch", pace[c], step);
        }
    }
    {   // A step longer than its sound's part of the loop: the voice goes down where the loop's next sound begins.
        Bursts rig(0, 0);                                 // steps of half the loop's time; a sound's part is a quarter
        rig.run(4.0, silence);
        bool right = true;
        double most = 0.0;
        for (size_t s = 3; s < 7; ++s) {
            size_t a = rig.from + s * 22050;
            if (rig.which(a + 300, a + 300 + 3528) < 0) right = false;
            most = std::fmax(most, rms(rig.out, a + 4500, a + 22050));
        }
        check(right && most < 0.0005, "a step longer than its sound: nothing of the loop's next sound is heard", most, 0.0);
    }
    {   // One sound: one step, again and again.
        Bursts rig(50, 0, [](size_t n) { return hit(n, LOOP_FROM + 20000, 3000, 440.0, 0.3); });
        rig.run(2.0, silence);
        bool right = rig.moody.burst_count == 1u && std::fabs(rig.place(0) - 20000.0) < 12.0;
        for (size_t s = 8; s < 16; ++s) {
            size_t a = rig.from + s * 44100 / 8;
            if (std::fabs(tone(rig.out, a + 300, a + 2700, 440.0) / 0.3 - 1.0) > 0.12) right = false;
        }
        check(right, "a loop of one sound: one step, that sound on every step", rig.moody.burst_count, 1.0);
    }
    {   // A quick run of notes is one sound; and of more than eight, the strongest eight.
        Bursts run(50, 0, [](size_t n) {
            return hit(n, LOOP_FROM + 1000, 1500, 440.0, 0.3) + hit(n, LOOP_FROM + 3205, 1500, 550.0, 0.3) + hit(n, LOOP_FROM + 5410, 1500, 660.0, 0.3)
                 + hit(n, LOOP_FROM + 23050, 3000, 330.0, 0.3);
        });
        run.run(1.0, silence);
        check(run.moody.burst_count == 2u && std::fabs(run.place(0) - 1000.0) < 12.0 && std::fabs(run.place(1) - 23050.0) < 12.0,
              "three notes a 20th of a second apart are one sound", run.moody.burst_count, 2.0);
        static const double level[9] = { 0.30, 0.10, 0.25, 0.35, 0.20, 0.40, 0.15, 0.32, 0.22 };
        Bursts many(50, 0, [](size_t n) {
            double v = 0.0;
            for (size_t h = 0; h < 9; ++h) v += hit(n, LOOP_FROM + h * 4900 + 500, 2000, 440.0, level[h]);
            return v;
        });
        many.run(1.0, silence);
        bool right = many.moody.burst_count == 8u;
        for (u32 s = 0; s < 8u && right; ++s) {
            size_t h = s < 1 ? 0 : s + 1;                 // all but the second, the weakest
            if (std::fabs(many.place(s) - (double)(h * 4900 + 500)) > 12.0) right = false;
        }
        check(right, "nine sounds: the strongest eight are the steps, in the loop's order", many.moody.burst_count, 8.0);
    }
    {   // The sense. At 0 nothing that comes in changes the pattern; further up what is loud enough stirs it: other
        // sounds than the next and other pitches; and once it is quiet again the pattern is as it was.
        Bursts still(50, 0), deaf(50, 0), low(50, 40), high(50, 40), least(50, 100), far(50, 20);
        Bursts* all[6] = { &still, &deaf, &low, &high, &least, &far };
        const double level[6] = { 0.0, 0.5, 0.2, 0.45, 0.004, 0.5 };
        for (int r = 0; r < 6; ++r) {
            all[r]->run(1.0, silence);
            all[r]->run(2.0, sine(1000.0, level[r]));
            all[r]->run(1.5, silence);
        }
        size_t a = still.from + 44100, b = a + 88200, end = still.out.size();
        check(same(still.out, deaf.out, still.from, end), "the sense at 0: what comes in changes nothing");
        check(same(still.out, low.out, still.from, end) && same(still.out, far.out, still.from, end), "the sense at 40: half as loud as the loop's loudest changes nothing; at 20 nothing does");
        check(!same(still.out, high.out, a, b) && !same(still.out, least.out, a, b), "at 40 what is louder than the loop stirs the pattern; at 100 next to nothing does");
        check(same(still.out, high.out, b + 22050, end) && same(still.out, least.out, b + 22050, end), "a third of a second after it the pattern is as it was");
        // Stirred: steps at other pitches than the loop's (an octave under, a fifth and an octave over).
        const double other[9] = { 150.0, 450.0, 600.0, 220.0, 660.0, 930.0, 1240.0, 1320.0, 1760.0 };
        const double base[9] = { 0.4, 0.4, 0.4, 0.2, 0.2, 0.3, 0.3, 0.1, 0.1 };
        size_t pitched = 0, plain = 0;
        double top = 0.0, jump = 0.0;
        for (size_t s = 9; s < 23; ++s) {
            size_t at = still.from + s * 44100 / 8;
            bool is = false;
            for (int o = 0; o < 9; ++o) if (tone(high.out, at + 300, at + 300 + 1600, other[o]) / base[o] > 0.6) is = true;
            if (is) ++pitched; else if (high.which(at + 300, at + 300 + 3528) >= 0) ++plain;
        }
        for (size_t n = high.from; n < end; ++n) {
            top = std::fmax(top, std::fabs(high.out[n] / FULL));
            jump = std::fmax(jump, std::fabs((high.out[n] - (double)high.out[n - 1]) / FULL));
        }
        check(pitched >= 5 && plain >= 1, "stirred: steps an octave under, a fifth over and an octave over, and some at the loop's pitch", (double)pitched, 10.0);
        check(top < 0.42 && jump < 0.06, "and no louder than the loop, no jump in it", jump, 0.06);
    }
    {   // Adding to the loop: for as long as the knob is held nothing stirs the pattern; let go, it is stirred again.
        Bursts wild(50, 100), still(50, 0);
        Bursts* both[2] = { &wild, &still };
        size_t let_go = 0;
        for (int r = 0; r < 2; ++r) {
            both[r]->run(1.0, silence);
            both[r]->press();
            both[r]->run(0.8, sine(660.0, 0.3));
            both[r]->release();
            let_go = both[r]->frames;
            both[r]->run(1.0, sine(660.0, 0.3));
        }
        check(same(wild.out, still.out, wild.from, let_go), "adding to the loop at all of the sense: the pattern is not stirred while the knob is held");
        check(!same(wild.out, still.out, let_go, wild.out.size()), "and is again once it is let go");
        check(same(wild.ring, still.ring, 0, wild.ring.size()), "what was added is the sound that came in, the same whatever the sense");
    }
    {   // The clock turned down: the steps as much longer as the loop, the tones as much lower.
        Bursts rig(50, 0);
        rig.knobs.clock = 8;                              // half the clock: an octave down, 2 seconds
        rig.run(4.5, silence);
        size_t step = 88200 / 8, with = 0;
        bool right = true;
        for (size_t s = 8; s < 16; ++s) {
            size_t a = rig.from + s * step;
            double low = tone(rig.out, a + 600, a + 600 + 7056, 150.0) / 0.4, high = tone(rig.out, a + 600, a + 600 + 7056, 300.0) / 0.4;
            if (low > 0.8) { ++with; if (high > 0.1) right = false; }
        }
        check(right && with == 2, "the clock at a half: the steps twice as long, the tones an octave down", (double)with, 2.0);
    }
    {   // From way to way and back while the loop plays: no jump, and the tape goes on along it.
        Rig rig;
        rig.run(1.2, sine(440.0, 0.3));
        rig.tap(silence);
        size_t from = rig.frames;
        const int ways[] = { MOODY_BURST, MOODY_STRETCH, MOODY_BURST, MOODY_TAPE, MOODY_STRETCH, MOODY_TAPE, MOODY_BURST, MOODY_TAPE };
        double longest = 0.0;
        for (size_t w = 0; w < sizeof ways / sizeof ways[0]; ++w) {
            rig.knobs.way = ways[w];
            rig.knobs.pace = (int)(w * 31 % 101);
            rig.knobs.sense = (int)(w * 37 % 101);
            rig.run(w & 1 ? 0.004 : 0.31, silence);
            longest = std::fmax(longest, (double)rig.moody.way);
        }
        rig.run(0.5, silence);
        double jump = 0.0;
        for (size_t n = from; n < rig.out.size(); ++n) jump = std::fmax(jump, std::fabs((rig.out[n] - (double)rig.out[n - 1]) / FULL));
        check(jump < 0.03 && rig.moody.way == (u32)MOODY_TAPE && rig.moody.grain_gain == 0, "from way to way while it plays: no jump", jump, 0.03);
        double level = tone(rig.out, rig.out.size() - 8820, rig.out.size(), 440.0);
        check(std::fabs(level / 0.3 - 1.0) < 0.1, "and back on the tape the loop as it was", level, 0.3);
    }
    {   // A tone all through the loop: nothing rises, so the loop from its start is the one sound.
        Rig rig;
        rig.run(1.2, sine(440.0, 0.3));
        rig.tap(silence);
        rig.knobs.way = MOODY_BURST;
        rig.knobs.pace = 50;
        rig.run(2.0, silence);
        double level = tone(rig.out, rig.out.size() - 44100, rig.out.size(), 440.0);
        check(rig.moody.burst_count == 1u && level > 0.2, "a loop of one tone all through: one sound, and it plays", level, 0.3);
    }
    {   // Added to in bursts: what is added is found.
        Rig rig;
        rig.run(1.2, silence);
        rig.tap(silence);
        rig.knobs.way = MOODY_BURST;
        rig.knobs.pace = 50;
        rig.run(1.0, silence);
        check(rms(rig.out, rig.out.size() - 22050, rig.out.size()) == 0.0 && rig.moody.burst_count == 1u && rig.moody.burst_peak == 0, "a loop of nothing: nothing is heard");
        size_t at = (size_t)rig.moody.at;
        rig.press();
        rig.run(0.4, sine(660.0, 0.3));
        rig.release();
        rig.run(2.0, silence);
        double place = (double)rig.moody.burst_at[0] - (double)at;
        check(rig.moody.burst_count == 1u && std::fabs(place) < 600.0 && rms(rig.out, rig.out.size() - 44100, rig.out.size()) > 0.1,
              "added to in bursts: what was added is found where it was added, and played", place, 0.0);
    }
    {   // Every pace and sense on loops of every length and clock, with and without something coming in: nothing
        // outside the loop.
        bool inside = true;
        double top = 0.0;
        for (int c = 0; c < MOODY_CLOCKS; c += 3) {
            for (int len = 0; len <= 100; len += 20) {
                Rig rig;
                rig.knobs.clock = c;
                rig.run(0.6, sine(440.0, 0.3));
                rig.tap(silence);
                rig.knobs.length = len;
                rig.knobs.way = MOODY_BURST;
                for (int s = 0; s <= 10; ++s) {
                    rig.knobs.pace = s * 10;
                    rig.knobs.sense = (s * 30) % 101;
                    rig.knobs.place = (s * 43) % 101;
                    rig.run(0.12, s & 1 ? sine(700.0, 0.4) : Wave(silence));
                    for (int g = 0; g < 2; ++g) if (rig.moody.grain_at[g] < 0 || rig.moody.grain_at[g] >= (int)rig.moody.length) inside = false;
                    if (rig.moody.burst_count < 1u || rig.moody.burst_count > 8u) inside = false;
                    for (u32 e = 0; e < rig.moody.burst_count; ++e) if (rig.moody.burst_at[e] >= rig.moody.length) inside = false;
                }
                for (size_t n = 0; n < rig.out.size(); ++n) top = std::fmax(top, std::fabs(rig.out[n] / FULL));
            }
        }
        check(inside && top < 0.62, "every pace and sense on loops of every length: all stays in the loop", top, 0.62);
    }
}

// The mask, the dirt and the smear: what is made of the loop once it is read.
void colours() {
    // A loop of a tone, played with nothing coming in; `set` sets the rig's knobs before the loop is made.
    auto looped = [](const std::function<void(Rig&)>& set) {
        Rig* rig = new Rig();
        set(*rig);
        rig->run(1.0, sine(440.0, 0.25));
        rig->tap(silence);
        rig->run(1.0, silence);
        return rig;
    };
    Rig* plain = looped([](Rig&) {});
    size_t from = plain->frames - 22050, to = plain->frames;
    double level = rms(plain->out, from, to);
    {   // The dirt: next to nothing at 1, a bent tone at 60 (its third partial), and never louder for it.
        Rig* least = looped([](Rig& r) { r.knobs.dirt = 1; });
        Rig* hard = looped([](Rig& r) { r.knobs.dirt = 60; });
        Rig* most = looped([](Rig& r) { r.knobs.dirt = 100; });
        double l = rms(least->out, from, to), h = rms(hard->out, from, to), m = rms(most->out, from, to);
        check(std::fabs(l / level - 1.0) < 0.03, "dirt at 1: as loud as without", l / level, 1.0);
        check(tone(least->out, from, to, 1320.0) < 0.002, "dirt at 1: next to no third partial", tone(least->out, from, to, 1320.0), 0.0);
        {
            double last = 1.0e9;
            bool falls = true;
            for (int d = 10; d <= 100; d += 10) {
                Rig* at = looped([d](Rig& r) { r.knobs.dirt = d; });
                double v = rms(at->out, from, to);
                if (v > last * 1.08) falls = false;
                last = v;
                delete at;
            }
            check(falls, "dirt: step by step, never a jump up in loudness");
        }
        check(tone(hard->out, from, to, 1320.0) > 0.02, "dirt at 60: the tone is bent", tone(hard->out, from, to, 1320.0), 0.05);
        check(h > 0.5 * level && h < 1.06 * level && m > 0.3 * level && m < 1.0 * level, "dirt: no louder than without, and not gone", m / level, 0.5);
        {   // A quiet loop stays quiet: nothing is pulled up.
            Rig low, bare;
            low.knobs.dirt = 100;
            for (Rig* r : { &low, &bare }) {
                r->run(1.0, sine(440.0, 0.01));
                r->tap(silence);
                r->run(1.0, silence);
            }
            double quiet = rms(low.out, low.frames - 22050, low.frames), was = rms(bare.out, bare.frames - 22050, bare.frames);
            check(quiet > 0.3 * was && quiet < 1.0 * was, "dirt all the way on a quiet loop: no louder", quiet / was, 0.5);
        }
        {   // In every way of playing, and with the mask's bend: one bend, held.
            Rig* both = looped([](Rig& r) { r.knobs.way = MOODY_MASKED; r.knobs.sense = 50; r.knobs.depth = 100; r.knobs.dirt = 50; });
            double before = rms(both->out, from, to);
            both->run(0.3, sine(90.0, 0.5));
            Rig* bare = looped([](Rig&) {});
            bare->run(0.3, sine(90.0, 0.5));
            double hit = rms(both->out, to + 2205, both->frames), whole = rms(bare->out, to + 2205, bare->frames);
            check(before < 1.06 * level && hit < before * 1.02 && hit < whole, "dirt and the mask together: bent more by what comes in, and no louder", hit / whole, 0.45);
            delete both; delete bare;
        }
        bool sides = true;
        for (size_t n = from; n < to; ++n) if (hard->out[n] != hard->out_right[n]) sides = false;
        check(sides, "dirt: both sides alike where the loop is");
        delete least; delete hard; delete most;
    }
    {   // Masked: the tape to the bit with a sense of 0, and with nothing coming in; broken while something loud
        // comes in, and for a moment after; then the tape again, to the bit.
        Rig* never = looped([](Rig& r) { r.knobs.way = MOODY_MASKED; r.knobs.depth = 100; });
        check(same(never->out, plain->out, 0, to), "masked with a sense of 0: the tape, to the bit");
        Rig* quiet = looped([](Rig& r) { r.knobs.way = MOODY_MASKED; r.knobs.depth = 100; r.knobs.sense = 50; });
        check(same(quiet->out, plain->out, 0, to), "masked with nothing coming in: the tape, to the bit");
        plain->run(0.3, sine(90.0, 0.5));
        quiet->run(0.3, sine(90.0, 0.5));
        size_t hit_from = to + 2205, hit_to = plain->frames;
        double broken = rms(quiet->out, hit_from, hit_to), whole = rms(plain->out, hit_from, hit_to);
        check(quiet->moody.mask_env == (u32)MOODY_ONE, "masked: what comes in loud holds the mask all the way", quiet->moody.mask_env, MOODY_ONE);
        check(tone(quiet->out, hit_from, hit_to, 1320.0) > 0.015 && broken > 0.3 * whole && broken < 0.75 * whole, "masked: the loop is broken while it comes in, and quieter for it", broken / whole, 0.5);
        double most = 0.0;
        for (size_t n = hit_from; n < hit_to; ++n) most = std::max(most, std::fabs(quiet->out[n] / FULL));
        check(most <= 0.0945 && most > 0.085, "masked all the way: nothing over three eighths of how loud the loop is", most, 0.09375);
        {   // Never louder: a quiet loop, a loop that dies away, at every depth, while it is broken and as the mask lets go.
            double worst = 0.0;
            for (int kind = 0; kind < 2; ++kind) for (int depth = 10; depth <= 100; depth += 15) {
                Wave made = kind == 0 ? sine(440.0, 0.02)
                          : Wave([](size_t n) { double t = (double)(n % 11025) / 44100.0; return 0.4 * std::exp(-t * 14.0) * std::sin(2.0 * PI * 330.0 * t); });
                Rig with, without;
                with.knobs.way = MOODY_MASKED;
                with.knobs.sense = 50;
                with.knobs.depth = depth;
                for (Rig* r : { &with, &without }) {
                    r->run(1.0, made);
                    r->tap(silence);
                    r->run(0.5, silence);
                    r->run(0.25, sine(90.0, 0.5));
                    r->run(0.5, silence);
                }
                size_t end = with.frames;
                for (size_t at = end - 33075; at + 2205 <= end; at += 2205) {   // 50 ms at a time
                    double b = rms(with.out, at, at + 2205), w = rms(without.out, at, at + 2205);
                    if (w > 1e-4) worst = std::max(worst, b / w);
                }
            }
            check(worst < 1.08, "masked: never louder than the loop, whatever the loop and the depth", worst, 1.0);
        }
        plain->run(1.0, silence);
        quiet->run(1.0, silence);
        check(quiet->moody.mask_env == 0u && same(quiet->out, plain->out, plain->frames - 22050, plain->frames), "masked: half a second after, the tape again to the bit");
        {   // Only where the loop is at its loudest: a loop loud in its first half and quiet in its second. Near the
            // middle of the variance the quiet half stays the tape's to the bit while the loud one is broken; at
            // the end both are broken.
            auto halves = [](int depth) {
                Rig* rig = new Rig();
                rig->knobs.way = MOODY_MASKED;
                rig->knobs.sense = depth < 0 ? 0 : 50;
                rig->knobs.depth = depth < 0 ? 100 : depth;
                rig->knobs.mix = 100;                       // the loop alone: what comes in is not heard, only what it does
                rig->run(1.0, [](size_t n) { return (n % 44100 < 22050 ? 0.3 : 0.06) * std::sin(2.0 * PI * 440.0 * (double)n / 44100.0); });
                rig->tap(silence);
                rig->run(0.5, silence);
                rig->run(2.0, sine(90.0, 0.5));
                return rig;
            };
            Rig* bare = halves(-1);
            Rig* tops = halves(60);
            Rig* crushed_tops = halves(40);
            Rig* whole = halves(100);
            // 10 ms at a time over the last two seconds: a piece counts as loud or quiet where the tape is so for
            // 50 ms to either side of it.
            size_t pieces[2] = { 0, 0 };
            auto told = [&](Rig* rig, bool loud, bool& changed, bool& kept) {
                changed = false; kept = true;
                size_t end = bare->frames, piece = 441;
                for (size_t at = end - 2 * 44100 + 5 * piece; at + 6 * piece <= end; at += piece) {
                    bool is = true;
                    for (int k = -5; k <= 5; ++k) {
                        double v = rms(bare->out, at + k * (long)piece, at + (k + 1) * (long)piece);
                        if (loud ? v < 0.15 : (v > 0.06 || v < 0.02)) is = false;
                    }
                    if (!is) continue;
                    ++pieces[loud ? 1 : 0];
                    if (!same(rig->out, bare->out, at, at + piece)) { changed = true; kept = false; }
                }
            };
            bool changed, kept;
            told(tops, true, changed, kept);
            bool tops_loud = changed;
            told(tops, false, changed, kept);
            check(tops_loud && kept, "masked near the middle: only the loud half of the loop is bent");
            told(crushed_tops, true, changed, kept);
            bool crushed_loud = changed;
            told(crushed_tops, false, changed, kept);
            check(crushed_loud && kept, "crushed near the middle: only the loud half of the loop");
            told(whole, true, changed, kept);
            bool whole_loud = changed;
            told(whole, false, changed, kept);
            check(whole_loud && changed, "masked at the end: all of the loop is bent");
            check(pieces[0] > 100 && pieces[1] > 100, "(and both halves were looked at)", pieces[0], 200);
            delete bare; delete tops; delete crushed_tops; delete whole;
        }
        Rig* none = looped([](Rig& r) { r.knobs.way = MOODY_MASKED; r.knobs.depth = MOODY_DEPTH_NONE; r.knobs.sense = 50; });
        none->run(0.3, sine(90.0, 0.5));
        check(same(none->out, plain->out, to, to + 13230), "masked at the middle of the variance: nothing is broken");
        {   // Under the middle the loop is crushed: frames held, on a grid, and no louder; then the tape again.
            Rig* crushed = looped([](Rig& r) { r.knobs.way = MOODY_MASKED; r.knobs.depth = 0; r.knobs.sense = 50; });
            crushed->run(0.3, sine(90.0, 0.5));
            size_t a = to + 2205, b = crushed->frames;
            size_t stays = 0;
            double top = 0.0;
            for (size_t n = a + 1; n < b; ++n) {
                if (crushed->out[n] == crushed->out[n - 1]) ++stays;
                top = std::max(top, std::fabs(crushed->out[n] / FULL));
            }
            double c = rms(crushed->out, a, b), w = rms(plain->out, a, b);
            check(stays > (b - a) * 9 / 10, "crushed all the way: a frame is held for sixteen", (double)stays / (b - a), 0.94);
            check(c > 0.2 * w && c < 1.0 * w && top < 0.25, "crushed: quieter, not gone, nothing over the loop's loudest", c / w, 0.6);
            Rig* half = looped([](Rig& r) { r.knobs.way = MOODY_MASKED; r.knobs.depth = 25; r.knobs.sense = 50; });
            half->run(0.3, sine(90.0, 0.5));
            double hc = rms(half->out, a, b);
            check(!same(half->out, plain->out, a, b) && hc > c && hc < 1.03 * w, "crushed half way: less of it, no louder", hc / w, 0.8);
            crushed->run(1.0, silence);
            check(crushed->moody.mask_env == 0u && same(crushed->out, plain->out, plain->frames - 22050, plain->frames), "crushed: half a second after, the tape again to the bit");
            delete crushed; delete half;
        }
        // Held to add: not broken.
        Rig* adds = looped([](Rig& r) { r.knobs.way = MOODY_MASKED; r.knobs.depth = 100; r.knobs.sense = 50; });
        adds->press();
        adds->run(0.3, sine(90.0, 0.5));
        check(adds->moody.mask_env == 0u, "masked: nothing breaks the loop while the knob is held to add", adds->moody.mask_env, 0);
        delete never; delete quiet; delete none; delete adds;
    }
    {   // The smear: something beside the loop, the two sides apart; it dies away after the loop, and is gone.
        Rig* smeared = looped([](Rig& r) { r.knobs.smear = 60; });
        smeared->run(4.0, silence);
        plain->run(4.0, silence);
        size_t a = smeared->frames - 44100, b = smeared->frames;
        double s = rms(smeared->out, a, b), w = rms(plain->out, a, b);
        bool apart = false;
        for (size_t n = a; n < b; ++n) if (smeared->out[n] != smeared->out_right[n]) apart = true;
        check(apart, "smeared: the two sides are not alike");
        check(s > 0.6 * w && s < 1.5 * w, "smeared: about as loud as without", s / w, 1.0);
        smeared->tap(silence);                              // it listens again: the loop stops
        size_t stop = smeared->frames;
        smeared->run(12.0, silence);
        double soon = rms(smeared->out, stop + 22050, stop + 44100), later = rms(smeared->out, stop + 3 * 44100, stop + 4 * 44100);
        double late = rms(smeared->out, stop + 11 * 44100, stop + 12 * 44100);
        check(soon > 0.01 && later > 0.0005 && later < soon, "smeared: it goes on after the loop stops, dying away", later / soon, 0.2);
        check(late == 0.0, "smeared: and is gone ten seconds after", late, 0.0);
        bool step = false;                                  // its end is a fade, not a cut
        for (size_t n = stop + 9 * 44100; n < stop + 11 * 44100; ++n)
            if (std::fabs((double)smeared->out[n] - (double)smeared->out[n - 1]) / FULL > 0.0005) step = true;
        check(!step, "smeared: its end fades");
        // All the way: the loop itself is not heard, only what it leaves, about as loud; and for long it does not
        // build up. The loop here is a short click of a tone every half second, 0.6 s of 4 heard.
        auto clicks = [](int smear, double seconds) {
            Rig* rig = new Rig();
            rig->knobs.smear = smear;
            rig->run(1.0, [](size_t n) { size_t at = n % 22050; return at < 441 ? 0.5 * std::sin(2.0 * PI * 1000.0 * (double)at / 44100.0) : 0.0; });
            rig->tap(silence);
            rig->run(seconds, silence);
            return rig;
        };
        auto crest = [](Rig* rig) {
            double top = 0.0;
            for (size_t n = rig->frames - 2 * 44100; n < rig->frames; ++n) top = std::max(top, std::fabs(rig->out[n] / FULL));
            return top / rms(rig->out, rig->frames - 2 * 44100, rig->frames);
        };
        Rig* dry = clicks(0, 12.0);
        Rig* wash = clicks(100, 12.0);
        Rig* some = clicks(50, 12.0);
        double dry_level = rms(dry->out, dry->frames - 2 * 44100, dry->frames), wash_level = rms(wash->out, wash->frames - 2 * 44100, wash->frames);
        check(crest(dry) > 6.0 && crest(wash) < 4.5, "smeared all the way: the clicks are gone into one sound", crest(wash), 3.0);
        check(crest(some) > crest(wash) && crest(some) < crest(dry), "smeared half way: the clicks are still there, softer", crest(some), 5.0);
        check(wash_level > 0.5 * dry_level && wash_level < 1.6 * dry_level, "smeared all the way: about as loud as the loop", wash_level / dry_level, 1.0);
        Rig* longer = clicks(100, 40.0);
        double long_level = rms(longer->out, longer->frames - 2 * 44100, longer->frames);
        check(long_level < 1.15 * wash_level, "smeared all the way for long: it does not build up", long_level / wash_level, 1.0);
        // Turned off and on again while it plays: nothing of the old sound comes back.
        Rig* again = clicks(100, 3.0);
        again->knobs.smear = 0;
        again->run(0.01, silence);
        again->knobs.smear = 100;
        again->run(0.012, silence);
        size_t back = again->frames;
        double first = rms(again->out, back - 256, back);
        check(first < 0.1 * wash_level, "smeared, off and on again: it begins from nothing", first / wash_level, 0.0);
        delete smeared; delete dry; delete wash; delete some; delete longer; delete again;
    }
    {   // All three at once at their most, on a loop at full scale with full scale coming in: held, nothing wraps.
        Rig* all = new Rig();
        Wave loud = [](size_t n) { return (n / 50) % 2 ? 1.0 : -1.0; };
        all->knobs.way = MOODY_MASKED;
        all->knobs.depth = all->knobs.sense = all->knobs.dirt = all->knobs.smear = 100;
        all->knobs.mix = 50;
        all->run(1.0, loud);
        all->tap(loud);
        all->run(3.0, loud);
        bool wraps = false;
        for (size_t n = all->frames - 3 * 44100 + 1; n < all->frames; ++n) {
            double step = std::fabs((double)all->out[n] - (double)all->out[n - 1]) / FULL;
            if (step > 1.9) wraps = true;
        }
        check(!wraps, "all three at their most on a full loop: the sum is held");
        delete all;
    }
    {   // From every way into every other while the loop plays, with dirt, smear and something coming in: the loop
        // goes on, nothing wraps, and back as a tape without the three it is the plain loop again.
        Wave played = [](size_t n) { return (n / 11025) % 2 ? 0.4 * std::sin(2.0 * PI * 90.0 * (double)n / 44100.0) : 0.0; };
        bool wraps = false, silent = false;
        for (int from_way = 0; from_way < MOODY_WAYS; ++from_way) for (int to_way = 0; to_way < MOODY_WAYS; ++to_way) {
            if (from_way == to_way) continue;
            Rig rig;
            rig.knobs.mix = 50;
            rig.knobs.sense = 60;
            rig.knobs.depth = 100;
            rig.knobs.dirt = 40;
            rig.knobs.smear = 60;
            rig.knobs.way = from_way;
            rig.run(1.0, sine(440.0, 0.25));
            rig.tap(silence);
            rig.run(1.0, played);
            size_t change = rig.frames;
            rig.knobs.way = to_way;
            rig.run(0.02, played);                          // and on again before the first change is done
            rig.knobs.way = from_way;
            rig.run(0.003, played);
            rig.knobs.way = to_way;
            rig.run(1.5, played);
            for (size_t n = change + 1; n < rig.frames; ++n)
                if (std::fabs((double)rig.out[n] - (double)rig.out[n - 1]) / FULL > 0.7) wraps = true;
            if (rms(rig.out, rig.frames - 22050, rig.frames) < 0.003) silent = true;
        }
        check(!wraps, "every way into every other, with dirt and smear: nothing wraps");
        check(!silent, "every way into every other: the loop goes on");
    }
    delete plain;
}

void small_things() {
    check(moody_over(0x80000000u, 97392u) == 0x80000000u / 97392u && moody_over(1000u, 7u) == 142u && moody_over(5u, 9u) == 0u, "the division by hand");
    check(moody_times(2147483647, MOODY_ONE) == 2147483647 && moody_times((int)0x80000000u, MOODY_ONE) == (int)0x80000000u && moody_times(-5, 0) == 0, "a gain of one is one");
    check(moody_add(2147483647, 1) == 2147483647 && moody_add((int)0x80000000u, -1) == (int)0x80000000u && moody_add(3, -5) == -2, "sums are held");
    check(moody_length(65536u, 100) == 65536u && moody_length(65536u, 50) == 16382u && moody_length(65536u, 99) > 64000u && moody_length(65536u, 0) == 64u && moody_length(40u, 0) == 16u, "the lengths", moody_length(65536u, 50), 16382);
    {
        bool rises = true;
        for (int l = 1; l <= 100; ++l) if (moody_length(65536u, l) < moody_length(65536u, l - 1)) rises = false;
        check(rises, "the lengths: never shorter with more of the knob");
    }
    check(sizeof(Moody) <= 768u && MOODY_BYTES == 557056 && 2u * MOODY_SMEAR_SLOTS <= (u32)MOODY_SMEAR_BYTES
          && MOODY_SMEAR_A1_LONG + MOODY_SMEAR_MOVES + 2 < MOODY_SMEAR_A1 && MOODY_SMEAR_B1_LONG + MOODY_SMEAR_MOVES + 2 < MOODY_SMEAR_B1,
          "the sizes (the smear's delays lie behind the ring)", sizeof(Moody), 768);
    for (int c = 0; c < MOODY_CLOCKS; ++c) {
        double rate = MOODY_CLOCK_HZ[c] * 65536.0 / 64000.0 * 65536.0 / 44100.0;
        check(std::fabs(rate - MOODY_RATE[c]) <= 0.5, "a clock's rate is the one worked out", MOODY_RATE[c], rate);
    }
}

}   // namespace

// The base's word for a tempo: a 96th of a beat in frames, times 2^18.
u32 period_of(double bpm) { return (u32)std::llround(44100.0 * 60.0 / bpm / 96.0 * 262144.0); }

// The frames the loop takes on the whole: from how often its head came round in so many seconds.
double pass_frames(Rig& rig, double seconds, size_t* passes_out = 0) {
    size_t first = 0, last = 0, passes = 0, blocks = (size_t)(seconds * 44100.0 / 64.0);
    int before = rig.moody.at;
    for (size_t b = 0; b < blocks; ++b) {
        rig.run(0.001, silence);
        if (rig.moody.at < before) {
            if (first == 0) first = rig.frames; else ++passes;
            last = rig.frames;
        }
        before = rig.moody.at;
    }
    if (passes_out) *passes_out = passes;
    return passes ? (double)(last - first) / (double)passes : 0.0;
}

void in_time() {
    {   // Free, the lengths and notes chosen for the tempo are nothing: the same sound to the bit.
        Rig plain, set;
        Rig* both[2] = { &plain, &set };
        set.knobs.division = 2;
        set.knobs.step_note = 7;
        set.knobs.grain_note = 0;
        for (int r = 0; r < 2; ++r) {
            both[r]->run(1.2, chord);
            both[r]->tap(silence);
            both[r]->knobs.length = 60;
            both[r]->run(0.5, silence);
            both[r]->knobs.way = MOODY_STRETCH;
            both[r]->run(0.5, silence);
            both[r]->knobs.way = MOODY_BURST;
            both[r]->run(0.5, silence);
        }
        check(same(plain.out, set.out, 0, plain.out.size()) && set.moody.division_now == -1 && set.moody.division_most == -1,
              "free: what is chosen for the tempo changes nothing, to the bit");
    }
    {   // The slowest clock, where a slot is half a thousandth of a second: an eighth of a bar at 120 is 11025
        // frames, 499.97 slots. The loop keeps the beat on the whole, to less than a frame a time through.
        Rig rig;
        rig.knobs.clock = 0;
        rig.knobs.period = period_of(120.0);
        rig.knobs.division = 4;
        rig.run(3.0, sine(220.0, 0.3));
        rig.tap(silence);
        check(rig.moody.division_most == 11 && rig.moody.division_now == 4, "in time at 2000 Hz after three seconds: a bar at 120 fits, two do not",
              rig.moody.division_most, 11);
        size_t passes = 0;
        double took = pass_frames(rig, 30.0, &passes);
        check(passes > 100 && std::fabs(took - 11025.0) < 1.0, "an eighth of a bar at 120: the loop takes 11025 frames on the whole", took, 11025.0);
        // Twice as fast it takes half of that; backward the same.
        rig.knobs.speed = 6;
        rig.run(0.5, silence);
        took = pass_frames(rig, 20.0, &passes);
        check(passes > 100 && std::fabs(took - 5512.5) < 1.0, "at twice the speed: half of that", took, 5512.5);
    }
    {   // An odd tempo at the fastest clock: a 16th of a bar at 97 is 6819.59 frames. And the longest that fits
        // into the loop's second is a third of a bar: asked for more, it is that.
        Rig rig;
        rig.knobs.period = period_of(97.0);
        rig.knobs.division = 2;
        rig.run(1.2, sine(220.0, 0.3));
        rig.tap(silence);
        double wanted = 44100.0 * 240.0 / 97.0 / 16.0;
        size_t passes = 0;
        double took = pass_frames(rig, 20.0, &passes);
        check(passes > 100 && std::fabs(took - wanted) < 1.0, "a 16th of a bar at 97: the loop takes 6819.6 frames on the whole", took, wanted);
        check(rig.moody.division_most == 7, "and the longest that fits into a second at 97 is a third of a bar", rig.moody.division_most, 7);
        rig.knobs.division = 14;
        took = pass_frames(rig, 12.0, &passes);
        wanted = 44100.0 * 240.0 / 97.0 / 3.0;
        check(rig.moody.division_now == 7 && passes >= 10 && std::fabs(took - wanted) < 8.0, "asked for eight bars: a third of one plays", took, wanted);
        bool inside = true;
        for (int place = 0; place <= 100 && inside; place += 5) {
            rig.knobs.division = place % 3;
            rig.knobs.place = place;
            rig.run(0.05, silence);
            if (rig.moody.offset + rig.moody.length > rig.moody.span || rig.moody.at < 0 || rig.moody.at >= (int)rig.moody.length) inside = false;
        }
        check(inside, "in time, moved through the loop: the part stays inside what was heard");
    }
    {   // The part lies at the end of what was heard. The loop is a second; at 125 half a bar is 0.96 seconds, the
        // last 42336 frames heard, 300 Hz in their first half and 700 Hz in their second. A quarter of a bar
        // plays the first half, moved all the way the second.
        Wave halves = [](size_t n) { return 0.3 * std::sin(2.0 * PI * (n < 52928 - 21168 ? 300.0 : 700.0) * (double)n / 44100.0); };
        Rig rig;
        rig.knobs.period = period_of(125.0);
        rig.knobs.division = 6;
        rig.run(1.2, halves);
        rig.tap(silence);
        rig.run(1.0, silence);
        double lead = 65536.0 - 42336.0 * 65536.0 / 44100.0;
        double low = tone(rig.out, rig.frames - 11025, rig.frames, 300.0), high = tone(rig.out, rig.frames - 11025, rig.frames, 700.0);
        check(low > 0.25 && high < 0.03 && std::fabs(rig.moody.offset - lead) < 2.5 && rig.moody.division_most == 8, "in time: the lengths lie at the end of what was heard", low, 0.3);
        rig.knobs.place = 100;
        rig.run(1.0, silence);
        low = tone(rig.out, rig.frames - 11025, rig.frames, 300.0), high = tone(rig.out, rig.frames - 11025, rig.frames, 700.0);
        check(high > 0.25 && low < 0.03 && std::fabs(rig.moody.offset - lead - 21168.0 * 65536.0 / 44100.0) < 2.5, "moved all the way: the last of them", high, 0.3);
        rig.knobs.place = 40;                               // nearer the first than the second: a whole number of lengths in
        rig.run(0.2, silence);
        check(std::fabs(rig.moody.offset - lead) < 2.5, "moved less than a length: not moved", rig.moody.offset, lead);
    }
    {   // A loop that is the length to the slot: a second at 120 is half a bar, all of what was heard.
        Rig rig;
        rig.knobs.period = period_of(120.0);
        rig.knobs.division = 14;
        rig.run(1.2, sine(220.0, 0.3));
        rig.tap(silence);
        size_t passes = 0;
        double took = pass_frames(rig, 20.0, &passes);
        check(rig.moody.division_now == 8 && rig.moody.length == rig.moody.span && std::fabs(took - 44100.0) < 4.0, "a loop of a second at 120: half a bar, all of it", took, 44100.0);
    }
    {   // In bursts a step is the note chosen: eighths of a bar at 120 are four a second; all the way up, 32nds.
        Bursts rig(50, 0);
        rig.knobs.period = period_of(120.0);
        rig.knobs.step_note = 3;
        rig.run(1.0, silence);
        u32 before = rig.moody.burst_beats;
        rig.run(10.0, silence);
        check(rig.moody.burst_beats - before == 40u, "in bursts, in time: eighths of a bar at 120 are 40 steps in ten seconds", rig.moody.burst_beats - before, 40.0);
        rig.knobs.step_note = 7;
        rig.run(0.5, silence);
        before = rig.moody.burst_beats;
        rig.run(10.0, silence);
        int steps = (int)(rig.moody.burst_beats - before);
        check(steps >= 159 && steps <= 161, "and 32nds are 160", steps, 160.0);
    }
    {   // Stretched, a grain begins every note chosen: 16ths of a bar at 120 are eight a second, so four lives.
        Rig rig;
        rig.knobs.period = period_of(120.0);
        rig.knobs.grain_note = 2;
        rig.knobs.division = 14;                            // the loop: half a bar, a second
        rig.run(1.2, chord);
        rig.tap(silence);
        rig.knobs.way = MOODY_STRETCH;
        rig.knobs.amount = 0;
        rig.run(1.0, silence);
        size_t lives = 0;
        u32 before = rig.moody.grain_phase;
        for (int b = 0; b < 6890; ++b) {                   // ten seconds
            rig.run(0.001, silence);
            if (rig.moody.grain_phase < before) ++lives;
            before = rig.moody.grain_phase;
        }
        check(lives >= 39 && lives <= 41, "stretched, in time: 16ths of a bar at 120 are 40 lives of a grain in ten seconds", (double)lives, 40.0);
        // A note too long for the loop is halved until a life is half the loop's time at most: halves of a bar
        // in a loop of half a bar become quarters of a second from grain to grain, two lives a second.
        rig.knobs.grain_note = 7;
        rig.run(1.0, silence);
        lives = 0;
        before = rig.moody.grain_phase;
        for (int b = 0; b < 6890; ++b) {
            rig.run(0.001, silence);
            if (rig.moody.grain_phase < before) ++lives;
            before = rig.moody.grain_phase;
        }
        check(lives >= 19 && lives <= 21, "a note too long for the loop is halved: quarters of a bar in a loop of half a bar", (double)lives, 20.0);
    }
    {   // The tempo is turned while the loop plays, and the way in time is switched on and off: no slot outside
        // the loop is read, and the sound never jumps to full scale.
        Rig rig;
        rig.run(1.2, sine(330.0, 0.3));
        rig.tap(silence);
        bool inside = true;
        for (int i = 0; i < 400 && inside; ++i) {
            rig.knobs.period = i % 7 == 3 ? 0u : period_of(40.0 + (double)((i * 37) % 200));
            rig.knobs.division = (i * 5) % 15;
            rig.knobs.way = (i / 50) & 3;
            rig.knobs.clock = (i / 20) % 11;
            rig.run(0.02, silence);
            if (rig.moody.offset + rig.moody.length > rig.moody.span || rig.moody.at < 0 || rig.moody.at >= (int)rig.moody.length) inside = false;
        }
        double most = 0.0;
        for (size_t n = 0; n < rig.out.size(); ++n) most = std::fmax(most, std::fabs(rig.out[n] / FULL));
        check(inside && most < 0.7, "tempo, clock, length and way turned about: the part stays inside the loop", most, 0.3);
    }
    // A tempo that is none (under 7 or over 1700 beats a minute) is free.
    {
        Rig rig;
        rig.knobs.period = 1000u;
        rig.run(1.2, chord);
        rig.tap(silence);
        rig.run(0.1, silence);
        check(rig.moody.division_now == -1 && rig.moody.length == rig.moody.span, "a tempo that is none: free");
    }
}

int main(int argc, char**) {
    said = argc > 1;
    small_things();
    untouched();
    loop_times();
    pitches();
    lengths();
    clean();
    adding();
    taps();
    mixes();
    apart();
    places();
    in_time();
    held_full();
    smooth_moves();
    stretched();
    bursts();
    colours();
    std::printf("%d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
