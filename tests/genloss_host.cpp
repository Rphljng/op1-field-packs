// genloss on a computer: the pack's own sound code (genloss/genloss_core.h) run over a WAV file, block by
// block as the unit runs it, so that the tape can be heard before anything goes onto a unit.
//
//   genloss_host demo out.wav                  writes a piece to try the tape on
//   genloss_host run in.wav out.wav wow flutter saturate mix high low failure model [hiss [fails]]
//                                              model 0 to 9 (off, vhs, porta, slow, dict, toy, reel, vhs 3, cam, cassette), the rest 0 to 100;
//                                              fails 0 drops and snags, 1 drops alone, 2 snags alone, 3 neither
//
// Reads PCM of 16, 24 or 32 bits and 32-bit float, one or two channels; writes 24 bits, two channels. The unit's
// effects run at 44.1 kHz: a file at another rate is played through as if it were at 44.1 kHz, with a warning.

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../genloss/genloss_core.h"

namespace {

struct Sound { std::vector<int> left, right; unsigned rate = 44100; };

unsigned word_at(const std::vector<unsigned char>& b, size_t at, unsigned bytes) {
    unsigned v = 0;
    for (unsigned i = 0; i < bytes; ++i) v |= (unsigned)b[at + i] << (8 * i);
    return v;
}

int clip31(double v) {
    if (v >= 2147483647.0) return 2147483647;
    if (v <= -2147483648.0) return (int)-2147483647 - 1;
    return (int)std::lrint(v);
}

bool read_wav(const char* path, Sound* sound, std::string* why) {
    FILE* f = std::fopen(path, "rb");
    if (!f) { *why = "cannot open it"; return false; }
    std::vector<unsigned char> b;
    unsigned char chunk[65536];
    size_t got;
    while ((got = std::fread(chunk, 1, sizeof chunk, f)) > 0) b.insert(b.end(), chunk, chunk + got);
    std::fclose(f);
    if (b.size() < 12 || std::memcmp(&b[0], "RIFF", 4) != 0 || std::memcmp(&b[8], "WAVE", 4) != 0) { *why = "not a WAV file"; return false; }
    unsigned format = 0, channels = 0, bits = 0;
    size_t data_at = 0, data_bytes = 0;
    for (size_t at = 12; at + 8 <= b.size();) {
        size_t bytes = word_at(b, at + 4, 4);
        if (bytes > b.size() - at - 8) bytes = b.size() - at - 8;
        if (std::memcmp(&b[at], "fmt ", 4) == 0 && bytes >= 16) {
            format = word_at(b, at + 8, 2);
            channels = word_at(b, at + 10, 2);
            sound->rate = word_at(b, at + 12, 4);
            bits = word_at(b, at + 22, 2);
            if (format == 0xfffe && bytes >= 26) format = word_at(b, at + 32, 2);   // the extensible form's own format
        } else if (std::memcmp(&b[at], "data", 4) == 0) {
            data_at = at + 8;
            data_bytes = bytes;
        }
        at += 8 + bytes + (bytes & 1);
    }
    bool pcm = format == 1 && (bits == 16 || bits == 24 || bits == 32), real = format == 3 && bits == 32;
    if (!data_at || channels < 1 || channels > 2 || !(pcm || real)) { *why = "needs PCM of 16, 24 or 32 bits or 32-bit float, one or two channels"; return false; }
    unsigned each = bits / 8;
    size_t frames = data_bytes / (each * channels);
    sound->left.resize(frames);
    sound->right.resize(frames);
    for (size_t i = 0; i < frames; ++i) {
        int side[2] = { 0, 0 };
        for (unsigned c = 0; c < channels; ++c) {
            unsigned raw = word_at(b, data_at + (i * channels + c) * each, each);
            if (real) {
                float v;
                std::memcpy(&v, &raw, 4);
                side[c] = clip31((double)v * 2147483648.0);
            } else {
                side[c] = (int)(raw << (32 - bits));       // the top bit is the sign
            }
        }
        sound->left[i] = side[0];
        sound->right[i] = channels == 2 ? side[1] : side[0];
    }
    return true;
}

bool write_wav(const char* path, const Sound& sound) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    unsigned frames = (unsigned)sound.left.size(), bytes = frames * 6;
    unsigned char head[44];
    auto put = [&](unsigned at, unsigned v, unsigned n) { for (unsigned i = 0; i < n; ++i) head[at + i] = (unsigned char)(v >> (8 * i)); };
    std::memcpy(head, "RIFF", 4); put(4, 36 + bytes, 4); std::memcpy(head + 8, "WAVEfmt ", 8); put(16, 16, 4);
    put(20, 1, 2); put(22, 2, 2); put(24, 44100, 4); put(28, 44100 * 6, 4); put(32, 6, 2); put(34, 24, 2);
    std::memcpy(head + 36, "data", 4); put(40, bytes, 4);
    std::fwrite(head, 1, sizeof head, f);
    std::vector<unsigned char> out(bytes);
    for (unsigned i = 0; i < frames; ++i) {
        unsigned l = (unsigned)sound.left[i] >> 8, r = (unsigned)sound.right[i] >> 8;
        unsigned char* p = &out[(size_t)i * 6];
        p[0] = (unsigned char)l; p[1] = (unsigned char)(l >> 8); p[2] = (unsigned char)(l >> 16);
        p[3] = (unsigned char)r; p[4] = (unsigned char)(r >> 8); p[5] = (unsigned char)(r >> 16);
    }
    bool good = std::fwrite(&out[0], 1, out.size(), f) == out.size();
    return std::fclose(f) == 0 && good;
}

// The piece to try the tape on: held chords of a soft electric piano (where wow and flutter show), then the same
// chords with a kick and a hat (where the drive and the top show). Sixteen seconds.
void demo(Sound* sound) {
    const double rate = 44100.0, pi = 3.14159265358979323846;
    const unsigned frames = 16 * 44100;
    std::vector<double> l(frames, 0.0), r(frames, 0.0);
    static const int chords[4][4] = { { 57, 60, 64, 67 }, { 53, 57, 60, 64 }, { 48, 55, 60, 64 }, { 55, 59, 62, 66 } };   // Am7, Fmaj7, C, Gmaj7
    for (unsigned bar = 0; bar < 8; ++bar) {
        unsigned start = bar * 2 * 44100;
        for (unsigned n = 0; n < 4; ++n) {
            double f = 440.0 * std::pow(2.0, (chords[bar & 3][n] - 69) / 12.0);
            double pan = 0.3 + 0.4 * (n / 3.0);
            unsigned first = start + n * 1300;                // the chord is rolled a little
            for (unsigned i = first; i < frames && i < first + (unsigned)(2.6 * rate); ++i) {
                double t = (i - first) / rate, v = 0.0;
                for (unsigned h = 1; h <= 5; ++h) v += std::sin(2.0 * pi * f * h * t) * std::exp(-t * (0.9 + 0.8 * h)) / (h * h);
                v *= 1.0 - std::exp(-t * 400.0);              // no click at the start
                l[i] += v * (1.0 - pan);
                r[i] += v * pan;
            }
        }
    }
    unsigned seed = 12345u;
    for (unsigned beat = 0; beat < 32; ++beat) {              // the second half: 120 beats a minute
        unsigned start = 8 * 44100 + beat * 11025;
        if ((beat & 1) == 0) {                                // a kick on each beat
            double phase = 0.0;
            for (unsigned i = 0; i < 9000 && start + i < frames; ++i) {
                double t = i / rate;
                phase += 2.0 * pi * (45.0 + 110.0 * std::exp(-t * 28.0)) / rate;
                double v = 0.9 * std::sin(phase) * std::exp(-t * 9.0);
                l[start + i] += v;
                r[start + i] += v;
            }
        }
        double last = 0.0;
        for (unsigned i = 0; i < 2200 && start + i < frames; ++i) {   // a hat on each eighth
            seed = seed * 1664525u + 1013904223u;
            double white = (int)(seed >> 8) / 8388608.0 - 1.0, v = (white - last) * 0.16 * std::exp(-(i / rate) * 70.0);
            last = white;
            l[start + i] += v * 0.7;
            r[start + i] += v;
        }
    }
    double most = 0.0;
    for (unsigned i = 0; i < frames; ++i) most = std::fmax(most, std::fmax(std::fabs(l[i]), std::fabs(r[i])));
    double scale = 0.5 * 2147483648.0 / most;                 // 6 dB below full scale
    sound->left.resize(frames);
    sound->right.resize(frames);
    for (unsigned i = 0; i < frames; ++i) {
        sound->left[i] = clip31(l[i] * scale);
        sound->right[i] = clip31(r[i] * scale);
    }
}

int usage() {
    std::fprintf(stderr, "genloss_host demo out.wav\ngenloss_host quiet out.wav\ngenloss_host run in.wav out.wav wow flutter saturate mix high low failure model [hiss [fails [held ...]]]\n"
                         "  model 0 to 9 (off, vhs, porta, slow, dict, toy, reel, vhs 3, cam, cassette), the rest 0 to 100; hiss 0 if not given;\n"
                         "  fails 0 drops and snags (if not given), 1 drops alone, 2 snags alone, 3 neither;\n"
                         "  held: the blue knob pushed down (a fault made by hand), as from:for in milliseconds (2000:150), as many as wanted\n");
    return 2;
}

}   // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::strcmp(argv[1], "demo") == 0) {
        Sound sound;
        demo(&sound);
        if (!write_wav(argv[2], sound)) { std::fprintf(stderr, "cannot write %s\n", argv[2]); return 1; }
        return 0;
    }
    if (argc == 3 && std::strcmp(argv[1], "quiet") == 0) {     // twelve seconds of nothing: what the tape adds of its own
        Sound sound;
        sound.rate = 44100;
        sound.left.assign(12 * 44100, 0);
        sound.right.assign(12 * 44100, 0);
        if (!write_wav(argv[2], sound)) { std::fprintf(stderr, "cannot write %s\n", argv[2]); return 1; }
        return 0;
    }
    if (argc < 12 || std::strcmp(argv[1], "run") != 0) return usage();
    Sound sound;
    std::string why;
    if (!read_wav(argv[2], &sound, &why)) { std::fprintf(stderr, "%s: %s\n", argv[2], why.c_str()); return 1; }
    if (sound.rate != 44100) std::fprintf(stderr, "%s is at %u Hz: played as if at 44100 Hz\n", argv[2], sound.rate);
    TapeKnobs knobs = { std::atoi(argv[4]), std::atoi(argv[5]), std::atoi(argv[6]), std::atoi(argv[7]),
                        std::atoi(argv[8]), std::atoi(argv[9]), std::atoi(argv[10]), std::atoi(argv[11]),
                        argc >= 13 ? std::atoi(argv[12]) : 0, 0, 0, 0 };
    int fails = argc >= 14 ? std::atoi(argv[13]) : 0;
    std::vector<std::pair<size_t, size_t> > held;             // the blue knob pushed down: from and to, in frames
    for (int i = 14; i < argc; ++i) {
        const char* colon = std::strchr(argv[i], ':');
        if (!colon) return usage();
        size_t from = (size_t)std::atoi(argv[i]) * 441 / 10;
        held.push_back(std::make_pair(from, from + (size_t)std::atoi(colon + 1) * 441 / 10));
    }
    knobs.drops_off = fails == 2 || fails == 3;
    knobs.snags_off = fails == 1 || fails == 3;
    size_t frames = sound.left.size() + 4410;                 // a tenth of a second more, for what the tape still holds
    frames += (64 - frames % 64) % 64;
    sound.left.resize(frames, 0);
    sound.right.resize(frames, 0);
    Tape* tape = (Tape*)std::calloc(1, sizeof(Tape));         // all zero, as the base hands an instance its memory
    for (size_t at = 0; at < frames; at += 64) {
        knobs.push = 0;
        for (size_t i = 0; i < held.size(); ++i) if (at >= held[i].first && at < held[i].second) knobs.push = 1;
        tape_block(tape, &sound.left[at], &sound.right[at], 64, &knobs);
    }
    std::free(tape);
    if (!write_wav(argv[3], sound)) { std::fprintf(stderr, "cannot write %s\n", argv[3]); return 1; }
    return 0;
}
