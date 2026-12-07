// Checks of genloss's sound code (genloss/genloss_core.h) on a computer: what the knobs do, measured.
//
//   c++ -std=c++11 -O1 -Wall -Werror -fsanitize=undefined -fno-sanitize-recover=undefined -o <out>/genloss_test tests/genloss_test.cpp
//
// The sanitizer stops the run at any signed sum or product that leaves 32 bits: the code's promise that nothing
// wraps round is checked on every frame of every check below.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../genloss/genloss_core.h"

namespace {

const double RATE = 44100.0, PI = 3.14159265358979323846, FULL = 2147483648.0;
enum { OFF = 0, VHS = 1, CASSETTE = 2, SLOW = 3, MEMO = 4, TOY = 5, REEL = 6, VHS_3 = 7, CAM = 8, BRIGHT = 9 };
int held_count = 0, failed_count = 0;
const char* const MODELS_SAID[TAPE_MODELS] = { "off", "vhs", "porta", "slow", "dict", "toy", "reel", "vhs 3", "cam", "cassette" };

void check(bool holds, const char* what, double seen) {
    std::printf("%s  %s (%.4g)\n", holds ? "holds " : "FAILS ", what, seen);
    if (holds) ++held_count; else ++failed_count;
}

struct Run { std::vector<int> left, right; };

// The knobs: the four on the unit's knobs, then high, low, failure, model and hiss, and failure's two switches; by
// default a plain tape.
TapeKnobs knobs(int wow, int flutter, int saturate, int mix, int high = 0, int low = 100, int failure = 0, int model = OFF, int hiss = 0,
                int drops_off = 0, int snags_off = 0) {
    TapeKnobs k = { wow, flutter, saturate, mix, high, low, failure, model, hiss, drops_off, snags_off };
    return k;
}

// Runs `in` (one channel, on both sides) through a tape started anew.
Run run(const std::vector<int>& in, TapeKnobs k) {
    Run out;
    out.left = in;
    out.right = in;
    size_t frames = in.size() - in.size() % 64;
    out.left.resize(frames);
    out.right.resize(frames);
    Tape* tape = (Tape*)std::calloc(1, sizeof(Tape));
    for (size_t at = 0; at < frames; at += 64) tape_block(tape, &out.left[at], &out.right[at], 64, &k);
    std::free(tape);
    return out;
}

std::vector<int> sine(double hz, double level, double seconds) {
    std::vector<int> v((size_t)(seconds * RATE));
    for (size_t i = 0; i < v.size(); ++i) v[i] = (int)std::lrint(level * (FULL - 1.0) * std::sin(2.0 * PI * hz * i / RATE));
    return v;
}

// The size of the part at `hz` in v[from..], as a fraction of full scale (a window keeps the neighbours out).
double part(const std::vector<int>& v, double hz, size_t from) {
    double re = 0.0, im = 0.0, sum = 0.0;
    size_t n = v.size() - from;
    for (size_t i = 0; i < n; ++i) {
        double w = 0.5 - 0.5 * std::cos(2.0 * PI * i / (n - 1)), x = v[from + i] / FULL, a = 2.0 * PI * hz * i / RATE;
        re += w * x * std::cos(a);
        im += w * x * std::sin(a);
        sum += w;
    }
    return 2.0 * std::sqrt(re * re + im * im) / sum;
}

double rms(const std::vector<int>& v, size_t from, size_t count) {
    double sum = 0.0;
    for (size_t i = from; i < from + count; ++i) sum += (v[i] / FULL) * (v[i] / FULL);
    return std::sqrt(sum / count);
}

double db(double ratio) { return 20.0 * std::log10(ratio > 1e-12 ? ratio : 1e-12); }

// How loud a sine of `hz` comes out of the tape against how loud it went in, in dB, at a level the tape does not bend.
double gain_at(double hz, TapeKnobs k) {
    std::vector<int> in = sine(hz, 0.03, 2.0);
    return db(part(run(in, k).left, hz, 22050) / part(in, hz, 22050));
}

// What the pedal's echo does to a sine of `hz`, in dB: the comb every machine has, the plain tape too.
double comb_at(double hz) {
    double a = 2.0 * PI * hz * TAPE_ECHO_BACK / RATE, g = TAPE_ECHO_GAIN / 65536.0;
    return db(std::sqrt((1.0 + g * std::cos(a)) * (1.0 + g * std::cos(a)) + g * std::sin(a) * g * std::sin(a)));
}

// The same with the comb taken off: the machine's colour and the owner's filters alone.
double colour_at(double hz, TapeKnobs k) { return gain_at(hz, k) - comb_at(hz); }

// The pitch of a sine as it strays, as a fraction off `hz`, one number for every period: from the times it crosses
// zero going up, each a mean over eight periods (that keeps out where between two frames a crossing is taken to be,
// and still follows a shake of 12 Hz at 1 kHz).
std::vector<double> pitch(const std::vector<int>& v, double hz, size_t from) {
    std::vector<double> crossings, strays;
    for (size_t i = from + 1; i < v.size(); ++i)
        if (v[i - 1] < 0 && v[i] >= 0) crossings.push_back((i - 1) + (0.0 - v[i - 1]) / ((double)v[i] - v[i - 1]));
    for (size_t i = 8; i < crossings.size(); ++i) strays.push_back(8.0 * RATE / (crossings[i] - crossings[i - 8]) / hz - 1.0);
    return strays;
}

double most_of(const std::vector<double>& v) {
    double most = 0.0;
    for (double x : v) most = std::fmax(most, std::fabs(x));
    return most;
}

double mean_size(const std::vector<double>& v) {
    double sum = 0.0;
    for (double x : v) sum += x * x;
    return std::sqrt(sum / v.size());
}

// How alike the first and the second half of a run of numbers are: 1 the same, 0 nothing in common.
double alike(const std::vector<double>& v) {
    size_t n = v.size() / 2;
    double ab = 0.0, aa = 0.0, bb = 0.0;
    for (size_t i = 0; i < n; ++i) { ab += v[i] * v[n + i]; aa += v[i] * v[i]; bb += v[n + i] * v[n + i]; }
    return ab / std::sqrt(aa * bb + 1e-30);
}

// The loudness of v in pieces of 10 ms, from `from`, in dB against the middle one of them.
std::vector<double> pieces(const std::vector<int>& v, size_t from) {
    std::vector<double> loud;
    for (size_t at = from; at + 441 <= v.size(); at += 441) loud.push_back(rms(v, at, 441));
    std::vector<double> sorted = loud;
    std::sort(sorted.begin(), sorted.end());
    double middle = sorted[sorted.size() / 2];
    for (double& x : loud) x = db(x / middle);
    return loud;
}

}   // namespace

int main() {
    const size_t SKIP = 22050;                                // half a second, for the filters to settle

    // The tables' reading: the points themselves at every tenth, and never outside the two points around.
    {
        bool points = true, between = true;
        for (int k = 0; k <= 100; ++k) {
            int v = tape_along(TAPE_DRIVE, k), a = TAPE_DRIVE[k / 10], b = TAPE_DRIVE[k / 10 + (k < 100)];
            if (k % 10 == 0 && v != a) points = false;
            if (v < a || v > b) between = false;
        }
        check(points, "a table read at a tenth is its point", 0);
        check(between, "a table read between two points lies between them", 0);
        check(tape_gain(100) == 65536u && tape_gain(0) == 0u && tape_squared(65536u) == 65536, "the knobs' ends are 0 and 65536", tape_gain(100));
        bool widths = true;
        for (int m = 0; m < TAPE_MODELS; ++m)
            if (TAPE_MODEL[m].width < 0 || TAPE_MODEL[m].width > TAPE_WIDTH_MOST || TAPE_MODEL[m].heat > 65536 || TAPE_MODEL[m].grit > 65536) widths = false;
        check(widths, "every model's memory is narrow enough for the tape's curve", 0);
        bool steps = true;
        for (int m = 0; m < TAPE_MODELS; ++m) {
            const TapeModel& one = TAPE_MODEL[m];
            for (int v : { one.high, one.high2, one.ring_f, one.ring, one.edge_f, one.edge_d, one.low1, one.low2, one.gain })
                if (v < 0 || v > 65536) steps = false;
            if (one.edge && one.edge_f + 2 * one.edge_d > 2 * 65536) steps = false;       // the edge stays stable
        }
        check(steps, "every model's steps are of 0 to 65536, and its edge is stable", 0);
    }

    // Every knob at 0, no model, the tape only: the sound as it came, one frame late, with the pedal's own echo: a
    // comb of 3.7 dB, a peak every 246 Hz.
    {
        std::vector<int> in = sine(1000.0, 0.25, 2.0);
        Run out = run(in, knobs(0, 0, 0, 100));
        double gain = db(part(out.left, 1000.0, SKIP) / part(in, 1000.0, SKIP)) - comb_at(1000.0);
        check(std::fabs(gain) < 0.1, "all at 0: 1 kHz at -12 dB comes out as loud but for the comb, dB", gain);
        double third = db(part(out.left, 3000.0, SKIP) / part(out.left, 1000.0, SKIP));
        check(third < -60.0, "all at 0: its third harmonic is below -60 dB", third);
        check(most_of(pitch(out.left, 1000.0, SKIP)) < 1e-4, "all at 0: the pitch stands still", most_of(pitch(out.left, 1000.0, SKIP)));
        check(out.left == out.right, "the two sides are treated alike", 0);
        check(std::fabs(colour_at(100.0, knobs(0, 0, 0, 100))) < 0.5, "all at 0: 100 Hz comes out as loud but for the comb, dB", colour_at(100.0, knobs(0, 0, 0, 100)));
        check(std::fabs(colour_at(10000.0, knobs(0, 0, 0, 100))) < 0.5, "all at 0: 10 kHz comes out as loud but for the comb, dB", colour_at(10000.0, knobs(0, 0, 0, 100)));
        double peak = gain_at(4.0 * RATE / TAPE_ECHO_BACK, knobs(0, 0, 0, 100)), dip = gain_at(4.5 * RATE / TAPE_ECHO_BACK, knobs(0, 0, 0, 100));
        check(peak - dip > 3.4 && peak - dip < 4.0 && peak > 1.4 && peak < 1.9, "all at 0: the comb is 3.7 dB from peak (986 Hz) to dip (1109 Hz), dB", peak - dip);
    }

    // Mix 0: bit for bit as it came, whatever the other knobs say.
    {
        std::vector<int> in = sine(440.0, 0.9, 1.0);
        Run out = run(in, knobs(100, 100, 100, 0, 100, 0, 100, TOY));
        in.resize(out.left.size());
        check(out.left == in, "mix 0: the sound goes out bit for bit", 0);
    }

    // The owner's filters.
    {
        double low_cut = colour_at(50.0, knobs(0, 0, 0, 100, 100, 100)), kept = colour_at(5000.0, knobs(0, 0, 0, 100, 100, 100));
        check(low_cut < -20.0 && kept > -1.0, "high 100: 50 Hz is down by more than 20 dB, 5 kHz is not", low_cut);
        double high_cut = colour_at(4000.0, knobs(0, 0, 0, 100, 0, 0)), stays = colour_at(100.0, knobs(0, 0, 0, 100, 0, 0));
        check(high_cut < -30.0 && stays > -1.5, "low 0: 4 kHz is down by more than 30 dB, 100 Hz is not", high_cut);
    }

    // The models' colours: each machine at a few places, against what its table was fitted to (the pedal's model
    // held against the pedal with its model off, and the machine's own gain).
    {
        struct Place { double hz, db; };
        struct Machine { int model; const char* what; Place place[4]; };
        const Machine MACHINES[] = {
            { VHS,      "vhs: +1.4 dB at 1 kHz, -4 at 2.5, -19 at 5, -34 at 8",              { { 1000, 1.4 }, { 2500, -4.1 }, { 5000, -19.4 }, { 8000, -34.0 } } },
            { CASSETTE, "porta: -2.8 dB at 50 Hz, +2.7 at 200, -2.2 at 1 kHz, -10 at 8",   { { 50, -2.8 }, { 200, 2.7 }, { 1000, -2.2 }, { 8000, -10.2 } } },
            { SLOW,     "slow: +2.5 dB at 400 Hz, -0.6 at 1 kHz, -8 at 1.6, -21 at 3.2",      { { 400, 2.5 }, { 1000, -0.6 }, { 1600, -8.2 }, { 3200, -20.8 } } },
            { MEMO,     "dict: -47.6 dB at 100 Hz, -11.4 at 800, +6.8 at 3.2 kHz, -1.3 at 8", { { 100, -47.6 }, { 800, -11.4 }, { 3200, 6.8 }, { 8000, -1.3 } } },
            { TOY,      "toy: -9 dB at 200 Hz, +3.7 at 1 kHz, -5.2 at 3.2 (past the notch), -5.1 at 5", { { 200, -9.0 }, { 1000, 3.7 }, { 3200, -5.2 }, { 5000, -5.1 } } },
            { REEL,     "reel: -1.4 dB at 50 Hz, +2.3 at 1 kHz, -1.7 at 3.2, -8.9 at 8",      { { 50, -1.4 }, { 1000, 2.3 }, { 3200, -1.7 }, { 8000, -8.9 } } },
            { VHS_3,    "vhs 3: +5.9 dB at 200 Hz, -0.3 at 400, -13.4 at 800, -34.8 at 1.6 kHz", { { 200, 5.9 }, { 400, -0.3 }, { 800, -13.4 }, { 1600, -34.8 } } },
            { CAM,      "cam: -3.1 dB at 50 Hz, -1.5 at 1 kHz, +6 at 2.5, -5 at 8",          { { 50, -3.1 }, { 1000, -1.5 }, { 2500, 6.0 }, { 8000, -5.0 } } },
            { BRIGHT,   "cassette: -6.7 dB at 200 Hz, -7.5 at 1 kHz, +5.8 at 5, +5.5 at 10",  { { 200, -6.7 }, { 1000, -7.5 }, { 5000, 5.8 }, { 10000, 5.5 } } },
        };
        for (const Machine& one : MACHINES) {
            double worst = 0.0;
            for (const Place& at : one.place) {
                double off = colour_at(at.hz, knobs(0, 0, 0, 100, 0, 100, 0, one.model)) - at.db;
                if (std::getenv("GENLOSS_SAY")) std::printf("    %s %g Hz: %.2f, to be %.2f\n", MODELS_SAID[one.model], at.hz, off + at.db, at.db);
                if (std::fabs(off) > std::fabs(worst)) worst = off;
            }
            check(std::fabs(worst) < 1.0, one.what, worst);
        }
        double notch = colour_at(2500.0, knobs(0, 0, 0, 100, 0, 100, 0, TOY)) - colour_at(1000.0, knobs(0, 0, 0, 100, 0, 100, 0, TOY));
        check(notch < -15.0, "toy: its notch at 2.5 kHz is 15 dB and more under its peak at 1 kHz", notch);
        // The owner's filters narrow a model's band and never widen it.
        double open = gain_at(6000.0, knobs(0, 0, 0, 100, 0, 100, 0, MEMO)), narrow = gain_at(6000.0, knobs(0, 0, 0, 100, 0, 30, 0, MEMO));
        check(narrow < open - 3.0, "low 30 on memo takes more top off than memo alone, dB", narrow - open);
        double wide = gain_at(6000.0, knobs(0, 0, 0, 100, 0, 100, 0, VHS_3)), same = gain_at(6000.0, knobs(0, 0, 0, 100, 0, 90, 0, VHS_3));
        check(std::fabs(wide - same) < 0.5, "low 90 on vhs 3, darker than that already, changes nothing, dB", same - wide);
    }

    // Saturate: odd harmonics, no even ones, never past full scale, and not much louder.
    {
        std::vector<int> in = sine(1000.0, 0.5, 2.0);
        Run out = run(in, knobs(0, 0, 100, 100));
        double first = part(out.left, 1000.0, SKIP);
        double third = db(part(out.left, 3000.0, SKIP) / first), second = db(part(out.left, 2000.0, SKIP) / first);
        check(third > -25.0, "saturate 100: 1 kHz at -6 dB has a third harmonic above -25 dB", third);
        check(second < -60.0, "saturate 100: and no second harmonic", second);
        double loud = db(first / part(in, 1000.0, SKIP));
        check(loud > -12.0 && loud < 6.0, "saturate 100: it comes out about as loud, dB", loud);
        std::vector<int> soft = sine(1000.0, 0.01, 2.0);
        double lift = db(part(run(soft, knobs(0, 0, 100, 100)).left, 1000.0, SKIP) / part(soft, 1000.0, SKIP)) - comb_at(1000.0);
        check(lift > -3.0 && lift < 9.0, "saturate 100: a quiet sound stays about as loud or comes up, dB", lift);
        // The memory: a sound smaller than its width is held back, on a machine with much of it.
        std::vector<int> tiny = sine(1000.0, 0.0005, 2.0);
        double plain = db(part(run(tiny, knobs(0, 0, 100, 100, 0, 100, 0, REEL)).left, 1000.0, SKIP) / part(tiny, 1000.0, SKIP));
        double gritty = db(part(run(tiny, knobs(0, 0, 100, 100, 0, 100, 0, TOY)).left, 1000.0, SKIP) / part(tiny, 1000.0, SKIP));
        double honk = gain_at(1000.0, knobs(0, 0, 0, 100, 0, 100, 0, TOY)) - gain_at(1000.0, knobs(0, 0, 0, 100, 0, 100, 0, REEL));
        check(gritty - honk < plain - 3.0, "saturate 100: toy's memory holds a very quiet sound back more than reel's, dB", gritty - honk - plain);
        double mid = db(part(run(in, knobs(0, 0, 50, 100)).left, 3000.0, SKIP) / part(run(in, knobs(0, 0, 50, 100)).left, 1000.0, SKIP));
        check(mid < third, "saturate 50 bends less than saturate 100, dB", mid);
        // The top of the knob: a sound 20 dB under full scale reaches the tape's most at 100 (where the curve alone
        // gives a third harmonic 20 dB under the sound; louder sounds are held there and get the rest), and not at 80.
        std::vector<int> usual = sine(1000.0, 0.1, 2.0);
        auto bent = [&](int saturate) {
            Run o = run(usual, knobs(0, 0, saturate, 100));
            return db(part(o.left, 3000.0, SKIP) / part(o.left, 1000.0, SKIP));
        };
        double at_60 = bent(60), at_80 = bent(80), at_100 = bent(100);
        check(at_100 > -21.0, "saturate 100: 1 kHz at -20 dB has a third harmonic above -21 dB", at_100);
        check(at_80 > at_60 + 6.0 && at_80 < at_100 - 6.0, "saturate 80 lies between 60 and 100, 6 dB and more from each", at_80);
        double level_100 = db(part(run(usual, knobs(0, 0, 100, 100)).left, 1000.0, SKIP) / part(usual, 1000.0, SKIP));
        check(level_100 > -3.0 && level_100 < 8.0, "saturate 100: 1 kHz at -20 dB comes out as loud or a little louder, dB", level_100);
    }

    // Hiss: none at 0; 50 dB under full scale at 50 and 30 at the most; each side its own; each machine's in its
    // own colour.
    {
        std::vector<int> silence(4 * 44100, 0);
        auto level = [&](const std::vector<int>& v) { return db(rms(v, 44100, v.size() - 44100)); };
        Run none = run(silence, knobs(0, 0, 0, 100));
        int most = 0;
        for (int x : none.left) most = std::abs(x) > most ? std::abs(x) : most;
        check(most == 0, "hiss 0: silence stays silence", most);
        Run half = run(silence, knobs(0, 0, 0, 100, 0, 100, 0, OFF, 50)), all = run(silence, knobs(0, 0, 0, 100, 0, 100, 0, OFF, 100));
        check(std::fabs(level(half.left) + 50.0) < 1.5, "hiss 50: 50 dB under full scale", level(half.left));
        check(std::fabs(level(all.left) + 30.0) < 1.5, "hiss 100: 30 dB under full scale", level(all.left));
        check(all.left != all.right && std::fabs(level(all.left) - level(all.right)) < 0.5, "hiss: each side its own, as loud", level(all.left) - level(all.right));
        // The hiss between `from` and `to` Hz against the hiss between 0.5 and 2 kHz, a frequency for a frequency.
        auto against = [&](int model, double from, double to) {
            Run o = run(silence, knobs(0, 0, 0, 100, 0, 100, 0, model, 100));
            double low_part = 0.0, other_part = 0.0;
            for (int i = 0; i < 40; ++i) {
                low_part += std::pow(part(o.left, 500.0 + 37.0 * i, 44100), 2.0);
                other_part += std::pow(part(o.left, from + (to - from) * i / 40.0, 44100), 2.0);
            }
            return db(std::sqrt(other_part / low_part));
        };
        auto bright = [&](int model) { return against(model, 8000.0, 9500.0); };
        // The pedal's hiss, a frequency for a frequency: 8 to 9.5 kHz is 6 dB under 0.5 to 2 kHz (white would be as
        // loud there, pink 9.5 dB under).
        double plain = bright(OFF), vhs = bright(VHS), memo = against(MEMO, 100.0, 300.0) - against(OFF, 100.0, 300.0);
        check(plain > -8.0 && plain < -4.0, "hiss on a plain tape: between white and pink, 8 to 9.5 kHz against 0.5 to 2 kHz, dB", plain);
        check(vhs < plain - 25.0, "hiss on vhs: its highs 25 dB and more under the plain tape's", vhs - plain);
        check(memo < -20.0, "hiss on memo: thin, 100 to 300 Hz 20 dB and more under the plain tape's", memo);
        Run dry = run(silence, knobs(0, 0, 0, 0, 0, 100, 0, OFF, 100));
        most = 0;
        for (int x : dry.left) most = std::abs(x) > most ? std::abs(x) : most;
        check(most == 0, "hiss 100 at mix 0: none of it is heard", most);
    }

    // Wow: single events, as deep as the pedal's (measured: 9.9 hundredths down and half of that up at its most,
    // 4.6 down at 12 o'clock, which is 70 here), with rests between, and never the same twice.
    {
        std::vector<int> in = sine(1000.0, 0.25, 40.0);
        std::vector<double> wow = pitch(run(in, knobs(100, 0, 0, 100)).left, 1000.0, 2 * 44100);
        double lowest = *std::min_element(wow.begin(), wow.end()), highest = *std::max_element(wow.begin(), wow.end());
        check(lowest < -0.085 && lowest > -0.12, "wow 100: the pitch dips by 8.5 to 12 hundredths", lowest);
        // The rises are half as deep, and stand on where the pitch rests: a little high, as the head comes back.
        std::vector<double> sorted = wow;
        std::sort(sorted.begin(), sorted.end());
        double middle = sorted[sorted.size() / 2];
        check(middle > 0.0 && middle < 0.015, "wow 100: between events the pitch rests up to 1.5 hundredths high", middle);
        check(highest - middle > 0.04 && highest - middle < 0.07, "wow 100: and rises by 4 to 7 from there: half as far", highest - middle);
        size_t resting = 0;
        for (double x : wow) if (std::fabs(x - middle) < 0.01) ++resting;
        double rest = (double)resting / wow.size();
        check(rest > 0.25 && rest < 0.7, "wow 100: it rests for 2.5 to 7 tenths of the time", rest);
        check(std::fabs(alike(wow)) < 0.5, "wow 100: the second half of its way is not the first again", alike(wow));
        std::vector<double> half = pitch(run(in, knobs(70, 0, 0, 100)).left, 1000.0, 2 * 44100);
        double dip = *std::min_element(half.begin(), half.end());
        check(dip < -0.04 && dip > -0.055, "wow 70: the pitch dips by 4 to 5.5 hundredths, as the pedal's at 12 o'clock", dip);
        std::vector<double> still = pieces(run(in, knobs(100, 0, 0, 100)).left, 2 * 44100);
        double steady = *std::max_element(still.begin(), still.end()) - *std::min_element(still.begin(), still.end());
        check(steady < 0.6, "wow 100: 1 kHz stays as loud, dB", steady);
        std::vector<double> top = pieces(run(sine(5500.0, 0.1, 40.0), knobs(70, 0, 0, 100)).left, 2 * 44100);
        double closes = *std::max_element(top.begin(), top.end()) - *std::min_element(top.begin(), top.end());
        check(closes > 2.0 && closes < 8.0, "wow 70: 5.5 kHz gives way by 2 to 8 dB with the events", closes);
    }

    // Flutter: a steady shake at 40.2 Hz (the pedal's: 2.45 hundredths either way at its most), restless beside it.
    {
        std::vector<int> in = sine(1000.0, 0.25, 40.0);
        Run shaken = run(in, knobs(0, 100, 0, 100));
        std::vector<double> flutter = pitch(shaken.left, 1000.0, 2 * 44100);
        double re = 0.0, im = 0.0;                            // the part at 40.2 Hz: a number for every period of 1 kHz
        for (size_t i = 0; i < flutter.size(); ++i) { re += flutter[i] * std::cos(2.0 * PI * 40.2 * i / 1000.0); im += flutter[i] * std::sin(2.0 * PI * 40.2 * i / 1000.0); }
        double shake = 2.0 * std::sqrt(re * re + im * im) / flutter.size();
        check(shake > 0.014 && shake < 0.026, "flutter 100: the pitch shakes at 40.2 Hz by 1.4 to 2.6 hundredths (through a mean of 8 ms)", shake);
        check(most_of(flutter) > 0.03 && most_of(flutter) < 0.15, "flutter 100: by 3 to 15 hundredths at its worst", most_of(flutter));
        check(mean_size(flutter) > shake * 0.75, "flutter 100: and there is more to it than the shake", mean_size(flutter) / shake);
        std::vector<double> loud = pieces(shaken.left, 2 * 44100);
        double swing = *std::max_element(loud.begin(), loud.end()) - *std::min_element(loud.begin(), loud.end());
        check(swing < 0.5, "flutter 100: the loudness stands still, dB", swing);
        std::vector<double> half = pitch(run(in, knobs(0, 70, 0, 100)).left, 1000.0, 2 * 44100);
        check(mean_size(half) > 0.007 && mean_size(half) < 0.012, "flutter 70: 0.7 to 1.2 hundredths on the average, as the pedal's at 12 o'clock", mean_size(half));
    }

    // Failure: the tape drops out, more with more of it, and not at all at 0; it snags; it crinkles, and the highs
    // go first; it pops with no sound going in.
    {
        std::vector<int> in = sine(1000.0, 0.25, 40.0);
        auto dropped = [&](int failure, int model) {
            std::vector<double> loud = pieces(run(in, knobs(0, 0, 0, 100, 0, 100, failure, model)).left, 2 * 44100);
            size_t down = 0;
            for (double x : loud) if (x < -6.0) ++down;
            return (double)down / loud.size();
        };
        double none = dropped(0, VHS), some = dropped(50, VHS), much = dropped(100, VHS);
        check(none == 0.0, "failure 0: no piece of the sound is down by 6 dB", none);
        check(much > 0.05 && much < 0.5, "failure 100: 5 to 50 hundredths of the pieces are", much);
        // Failure is the same in every machine: the tape itself, read block by block, does the same on two of them.
        // And its two switches: no drop with the drops off; no snag, no crinkle and no crackle with the snags off.
        {
            struct Seen { unsigned drops, snags, crinkles; };
            auto seen = [&](int model, int drops_off, int snags_off) {
                Tape* tape = (Tape*)std::calloc(1, sizeof(Tape));
                TapeKnobs k = knobs(0, 0, 0, 100, 0, 100, 100, model, 0, drops_off, snags_off);
                std::vector<int> quiet(64, 0), other(64, 0);
                Seen s = { 0, 0, 0 };
                bool dropping = false, snagging = false, crinkling = false;
                for (unsigned b = 0; b < 60u * 689u; ++b) {
                    tape_block(tape, &quiet[0], &other[0], 64, &k);
                    if (tape->drop_left && !dropping) ++s.drops;
                    if (tape->snag_left && !snagging) ++s.snags;
                    if (tape->dive_hold && !crinkling) ++s.crinkles;
                    dropping = tape->drop_left != 0;
                    snagging = tape->snag_left != 0;
                    crinkling = tape->dive_hold != 0;
                }
                std::free(tape);
                return s;
            };
            Seen plain = seen(OFF, 0, 0), toy = seen(TOY, 0, 0), no_drops = seen(OFF, 1, 0), no_snags = seen(OFF, 0, 1), neither = seen(OFF, 1, 1);
            check(plain.drops == toy.drops && plain.snags == toy.snags && plain.crinkles == toy.crinkles && plain.drops > 30,
                  "failure 100: a plain tape and toy fail alike, drop for drop", plain.drops);
            check(no_drops.drops == 0 && no_drops.crinkles > 600 && no_drops.snags > 30, "drops off: no drop, crinkles and snags still", no_drops.crinkles);
            check(no_snags.snags == 0 && no_snags.crinkles == 0 && no_snags.drops > 30, "snags off: no snag and no crinkle, drops still", no_snags.drops);
            check(neither.drops == 0 && neither.snags == 0 && neither.crinkles == 0, "both off: no drop, no snag, no crinkle", neither.crinkles);
            // The crackle and the pops go with the snags' switch, and with both off failure does nothing at all.
            std::vector<int> nothing(10 * 44100, 0);
            auto loudest = [&](int drops_off, int snags_off) {
                Run r = run(nothing, knobs(0, 0, 0, 100, 0, 100, 100, OFF, 0, drops_off, snags_off));
                int most = 0;
                for (int x : r.left) most = std::abs(x) > most ? std::abs(x) : most;
                return most;
            };
            check(loudest(1, 0) > 0, "drops off: it still crackles with no sound going in", loudest(1, 0));
            check(loudest(0, 1) == 0, "snags off: nothing with no sound going in", loudest(0, 1));
            Run failing = run(in, knobs(0, 0, 40, 100, 0, 100, 100, TOY, 0, 1, 1)), whole = run(in, knobs(0, 0, 40, 100, 0, 100, 0, TOY));
            check(failing.left == whole.left && failing.right == whole.right, "both off: failure 100 is the sound of failure 0, frame for frame", 0);
        }
        check(some > 0.0 && some < much * 0.5, "failure 50: some are, less than half as many as at 100", some);
        // The first half of the knob is a tape that fails a little: at 30 on a plain tape 5.5 kHz gives way now and
        // then and 1 kHz stays.
        {
            auto gave = [&](double hz, int failure, double under) {
                Run out = run(sine(hz, 0.1, 40.0), knobs(0, 0, 0, 100, 0, 100, failure, OFF));
                std::vector<double> loud;
                for (size_t at = 2 * 44100; at + 88 <= out.left.size(); at += 88) loud.push_back(rms(out.left, at, 88));
                std::vector<double> sorted = loud;
                std::sort(sorted.begin(), sorted.end());
                size_t down = 0;
                for (double x : loud) if (db(x / sorted[sorted.size() / 2]) < under) ++down;
                return (double)down / loud.size();
            };
            double highs_30 = gave(5500.0, 30, -3.0), mids_30 = gave(1000.0, 30, -3.0), highs_90 = gave(5500.0, 90, -3.0);
            check(highs_30 > 0.001 && highs_30 < highs_90 * 0.25, "failure 30: 5.5 kHz is down by 3 dB less than a quarter as often as at 90", highs_30 / highs_90);
            check(mids_30 < 0.01, "failure 30: 1 kHz is down by 3 dB for less than a hundredth of the time (a drop now and then)", mids_30);
        }
        // Snags, read off the tape itself (a drop or a crinkle hides the pitch from a count of zero crossings):
        // how many a second, how much further behind the head is after one, and how far the pitch falls.
        {
            struct Snags { double a_second, usual, deepest; };
            auto snags = [&](int failure) {
                Tape* tape = (Tape*)std::calloc(1, sizeof(Tape));
                TapeKnobs k = knobs(0, 0, 0, 100, 0, 100, failure, OFF);
                std::vector<int> quiet(64, 0), other(64, 0);
                std::vector<double> steps;
                double deepest = 0.0;
                int before = 0, was = 0;
                bool in_snag = false;
                for (unsigned b = 0; b < 120u * 689u; ++b) {
                    tape_block(tape, &quiet[0], &other[0], 64, &k);
                    if (tape->snag_left && !in_snag) before = was;
                    if (in_snag && !tape->snag_left) steps.push_back((tape->ramp - before) / 65536.0);
                    if (tape->snag_left) deepest = std::fmax(deepest, (tape->ramp - was) / 65536.0 / 64.0);
                    in_snag = tape->snag_left != 0;
                    was = tape->ramp;
                }
                std::free(tape);
                std::sort(steps.begin(), steps.end());
                Snags seen = { steps.size() / 120.0, steps.empty() ? 0.0 : steps[steps.size() / 2], deepest };
                return seen;
            };
            Snags most = snags(100), half = snags(50), few = snags(20), fewest = snags(10);
            check(most.a_second > 0.8 && most.a_second < 5.0, "failure 100: 0.8 to 5 snags a second", most.a_second);
            check(most.usual > 130.0 && most.usual < 400.0, "failure 100: a snag leaves the head 130 to 400 frames further behind", most.usual);
            check(most.deepest > 0.25 && most.deepest < 0.45, "failure 100: the pitch falls by 25 to 45 hundredths in the deepest", most.deepest);
            // Below, they are fewer and smaller: heard from the knob's start, a tape with small faults.
            check(few.a_second > 0.15 && few.a_second < 0.6, "failure 20: a snag every 2 to 7 seconds", few.a_second);
            check(few.deepest > 0.06 && few.deepest < 0.15, "failure 20: the pitch falls by 6 to 15 hundredths in the deepest", few.deepest);
            check(fewest.a_second > 0.05 && fewest.a_second < few.a_second && fewest.deepest < few.deepest, "failure 10: fewer and smaller than at 20", fewest.a_second);
            check(half.a_second > few.a_second && half.a_second < most.a_second && half.deepest > few.deepest && half.deepest < most.deepest,
                  "failure 50: between 20 and 100 in how many and how deep", half.a_second);
        }
        // The knob pushed down: a fault of the tape made by hand, on a tape that is otherwise still. Read off the
        // tape itself.
        {
            // The knob down for `held` blocks from block `press` on. What the head and the loudness did: before;
            // in the first 0.2 s; in all; and from a second after it came up.
            struct Pushed { double before, soon, fell, rose, quietest, after, left; unsigned faults; };
            auto push = [&](unsigned held, unsigned press) {
                Tape* tape = (Tape*)std::calloc(1, sizeof(Tape));
                TapeKnobs k = knobs(0, 0, 0, 100, 0, 100, 0, OFF);
                std::vector<int> quiet(64, 0), other(64, 0);
                Pushed seen = { 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0u };
                int was = 0, stood = 0;
                bool busy = false;
                for (unsigned b = 0; b < press + held + 3u * 689u; ++b) {
                    k.push = b >= press && b < press + held;
                    if (b == press) stood = tape->ramp;
                    tape_block(tape, &quiet[0], &other[0], 64, &k);
                    double fall = (tape->ramp - was) / 65536.0 / 64.0;       // the pitch down, as a part of itself
                    double loud = tape->drop_gain / 65536.0;
                    if (b > 8u && b < press) seen.before = std::fmax(seen.before, std::fmax(std::fabs(fall), 1.0 - loud));
                    if (b >= press && b < press + 138u) seen.soon = std::fmax(seen.soon, std::fmax(std::fabs(fall), 1.0 - loud));
                    if (b >= press) {
                        seen.fell = std::fmax(seen.fell, fall);
                        seen.rose = std::fmax(seen.rose, -fall);
                        seen.quietest = std::fmin(seen.quietest, loud);
                    }
                    if (b >= press + held + 689u) seen.after = std::fmax(seen.after, std::fmax(std::fabs(fall), 1.0 - loud));
                    bool now_ = tape->push_part || tape->push_scratch;
                    if (now_ && !busy) ++seen.faults;
                    busy = now_;
                    was = tape->ramp;
                }
                seen.left = (tape->ramp - stood) / 65536.0;                  // frames the head is further behind than it stood
                std::free(tape);
                return seen;
            };
            Pushed one = push(3, 689u);
            check(one.before == 0.0, "not pushed: the head stands still and the sound is whole", one.before);
            // 160 taps, each on a tape that has run a little longer, so each draws another fault.
            unsigned late = 0, lasting = 0, not_one = 0, dips = 0, jumps = 0, gaps = 0, both = 0;
            double deepest = 0.0, highest = 0.0, furthest = 0.0;
            for (unsigned i = 0; i < 160u; ++i) {
                Pushed seen = push(3, 689u + i * 29u);
                bool bent = seen.fell > 0.02, gap = seen.quietest < 0.6;
                if (seen.soon < 0.02) ++late;
                if (seen.after > 0.001) ++lasting;
                if (seen.faults != 1u) ++not_one;
                if (bent && seen.fell > seen.rose) ++dips;
                if (bent && seen.rose > seen.fell) ++jumps;
                if (gap) ++gaps;
                if (gap && bent) ++both;
                deepest = std::fmax(deepest, seen.fell);
                highest = std::fmax(highest, seen.rose);
                furthest = std::fmax(furthest, std::fabs(seen.left));
            }
            check(late == 0, "a tap at any of 160 moments: the pitch or the loudness has moved within a fifth of a second", late);
            check(not_one == 0, "a tap is one fault", not_one);
            check(lasting == 0 && furthest < 40.0, "a second after a tap nothing moves, and the head is back within a millisecond of where it stood", furthest);
            check(dips > 40 && dips < 110, "of 160 taps, 40 to 110 bend the pitch down more than up", dips);
            check(jumps > 30 && jumps < 90, "30 to 90 bend it up more than down", jumps);
            check(gaps > 50 && gaps < 110 && both > 30 && gaps - both > 5, "50 to 110 scratch, most of them with a bend, some alone", gaps);
            check(deepest > 0.25 && deepest < 0.36 && highest > 0.15 && highest < 0.27, "the deepest fall is 25 to 36 hundredths, the highest rise 15 to 27", highest);
            Pushed long_ = push(3u * 689u, 689u);
            check(long_.faults >= 4u && long_.faults <= 16u, "held for three seconds: 4 to 16 faults", long_.faults);
            check(long_.after <= 0.001, "and let go, a second on nothing moves", long_.after);
        }
        // Crinkles at the pedal's 12 o'clock (90): pieces of 2 ms; 5.5 kHz gives way far more often than 1 kHz.
        auto crinkled = [&](double hz, double under) {
            Run out = run(sine(hz, 0.1, 40.0), knobs(0, 0, 0, 100, 0, 100, 90, OFF));
            std::vector<double> loud;
            for (size_t at = 2 * 44100; at + 88 <= out.left.size(); at += 88) loud.push_back(rms(out.left, at, 88));
            std::vector<double> sorted = loud;
            std::sort(sorted.begin(), sorted.end());
            size_t down = 0;
            for (double x : loud) if (db(x / sorted[sorted.size() / 2]) < under) ++down;
            return (double)down / loud.size();
        };
        double mids = crinkled(1000.0, -6.0), highs = crinkled(5500.0, -6.0);
        check(highs > 0.05 && highs < 0.6, "failure 90: 5.5 kHz is down by 6 dB for 5 to 60 hundredths of the time", highs);
        check(mids > 0.002 && mids < highs * 0.6, "failure 90: 1 kHz far less often", mids / highs);
        std::vector<int> silence(20 * 44100, 0);
        Run pops = run(silence, knobs(0, 0, 0, 100, 0, 100, 100, OFF));
        int most = 0;
        for (int x : pops.left) most = std::abs(x) > most ? std::abs(x) : most;
        check(db(most / FULL) > -50.0 && db(most / FULL) < -25.0, "failure 100: it crackles and pops with no sound going in, 50 to 25 dB under full scale at its loudest", db(most / FULL));
        // The crackle, as hiss is: heard with nothing going in, more of it and louder with more failure, in the
        // machine's colour. How many ticks a second: the pieces of 1.5 ms louder than 70 dB under full scale,
        // counted where one begins.
        {
            struct Crackle { double a_second, loud, most; };
            auto crackle = [&](int failure, int model, int hiss) {
                Run out = run(silence, knobs(0, 0, 0, 100, 0, 100, failure, model, hiss, 1, 0));   // the drops off
                Crackle seen = { 0.0, db(rms(out.left, 44100, out.left.size() - 44100)), 0.0 };
                int most = 0;
                bool on = false;
                for (size_t at = 44100; at + 64 <= out.left.size(); at += 64) {
                    int peak = 0;
                    for (size_t i = at; i < at + 64; ++i) peak = std::abs(out.left[i]) > peak ? std::abs(out.left[i]) : peak;
                    bool now_ = db(peak / FULL) > -70.0;
                    if (now_ && !on) seen.a_second += 1.0 / 19.0;
                    on = now_;
                    most = peak > most ? peak : most;
                }
                seen.most = db(most / FULL);
                return seen;
            };
            Crackle none = crackle(0, OFF, 0), ten = crackle(10, OFF, 0), twenty = crackle(20, OFF, 0), fifty = crackle(50, OFF, 0), all = crackle(100, OFF, 0);
            check(none.most < -200.0, "failure 0: nothing with no sound going in", none.most);
            check(ten.a_second > 1.0 && ten.a_second < 6.0, "failure 10: 1 to 6 ticks a second with no sound going in", ten.a_second);
            check(twenty.a_second > 3.0 && twenty.a_second < 12.0 && twenty.most > -55.0 && twenty.most < -30.0,
                  "failure 20: 3 to 12 ticks a second, the loudest 55 to 30 dB under full scale", twenty.a_second);
            check(fifty.a_second > twenty.a_second * 2.0 && all.a_second > fifty.a_second * 2.0, "more at 50, more again at 100", all.a_second);
            check(all.loud > twenty.loud + 8.0, "failure 100: 8 dB and more louder than at 20, on the average", all.loud - twenty.loud);
            Crackle hiss = crackle(0, OFF, 28), dark = crackle(20, VHS_3, 0);
            std::printf("        the crackle on the average, dB under full scale: %.1f at 10, %.1f at 20, %.1f at 50, %.1f at 100; hiss 28 alone: %.1f\n",
                        ten.loud, twenty.loud, fifty.loud, all.loud, hiss.loud);
            check(dark.most < twenty.most - 6.0, "on vhs 3 the ticks are duller: their loudest 6 dB and more under the plain tape's", dark.most - twenty.most);
        }
        Run both = run(in, knobs(40, 40, 0, 100, 0, 100, 100, TOY));
        check(both.left == both.right, "the two sides fail together: one tape", 0);
    }

    // The worst a sound can be: full-scale noise and a full-scale square, every knob at its end, and the knobs
    // thrown about every block. The sanitizer is the check; the count below only says the run got through.
    {
        unsigned seed = 1u, blocks = 0;                      // 24,000 blocks: every model for a thousand at the ends, and a thousand thrown
        Tape* tape = (Tape*)std::calloc(1, sizeof(Tape));
        int left[64], right[64];
        long long most = 0;
        bool near = true;
        for (unsigned b = 0; b < 24000; ++b) {
            for (unsigned i = 0; i < 64; ++i) {
                seed = seed * 1664525u + 1013904223u;
                left[i] = (b % 12000) < 6000 ? (int)seed : ((i + b) & 32) ? 2147483647 : (int)-2147483647 - 1;
                right[i] = (b % 12000) < 6000 ? (int)(seed * 2654435761u) : left[i];
            }
            seed = seed * 1664525u + 1013904223u;
            unsigned s = seed >> 4;
            TapeKnobs k = (b % 1000) < 500 ? knobs(100, 100, 100, 100, (b / 1000) & 1 ? 100 : 0, (b / 1000) & 2 ? 0 : 100, 100, (b / 1000) % TAPE_MODELS, 100)
                                           : knobs(s % 101, (s >> 3) % 101, (s >> 6) % 101, (s >> 9) % 101, (s >> 12) % 101, (s >> 15) % 101, (s >> 18) % 101, (s >> 21) % 10 - 1, (s >> 25) % 101,
                                                   (s >> 1) & 1, (s >> 2) & 1);
            tape_block(tape, left, right, 64, &k);
            if (!tape->snap && (tape->delay < TAPE_NEAREST || (tape->delay >> 16) + 4 >= TAPE_LINE)) near = false;   // once it plays
            for (unsigned i = 0; i < 64; ++i) most = std::llabs((long long)left[i]) > most ? std::llabs((long long)left[i]) : most;
            ++blocks;
        }
        std::free(tape);
        check(blocks == 24000 && most <= 2147483648ll, "full-scale noise and square, knobs thrown about: nothing wraps", (double)most / FULL);
        check(near, "and the head stays between one frame behind and the line's length", 0);
    }

    // Silence in, silence out; and the same sound twice gives the same tape twice.
    {
        std::vector<int> in = sine(300.0, 0.5, 1.0);
        in.resize(3 * 44100, 0);
        Run out = run(in, knobs(60, 60, 60, 100, 20, 80, 0, CASSETTE));
        int most = 0;
        for (size_t i = out.left.size() - 22050; i < out.left.size(); ++i) most = std::abs(out.left[i]) > most ? std::abs(out.left[i]) : most;
        // What stays is the resonance's smallest steps going round: far below what sixteen bits hold.
        check(db(most / FULL) < -95.0, "after the sound, with failure 0, the tape is silent: below -95 dB", db(most / FULL));
        Run again = run(in, knobs(60, 60, 60, 100, 20, 80, 0, CASSETTE));
        check(again.left == out.left && again.right == out.right, "the same sound twice gives the same tape twice", 0);
    }

    std::printf("\n%d held, %d failed\n", held_count, failed_count);
    return failed_count == 0 ? 0 : 1;
}
