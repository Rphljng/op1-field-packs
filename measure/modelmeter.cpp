// modelmeter: what do a tape effect's machines do? The second session.
//
// A pedal (or genloss itself) gets a session of 24 takes in three parts:
//   A  thirteen takes, one for each model (off, 1 to 12), noise switched on, everything else at its least:
//      four seconds of noise (the model's band), a phrase (to hear), four seconds of nothing (the model's hiss)
//   B  six takes, failure at 12 o'clock, noise off, one for each of six models: 24 seconds of the two tones of the
//      first session (drops, snags, crinkles, read as tapemeter reads them), six seconds of nothing, a phrase
//   C  five takes, model off, saturate at its least, 9, 12, 3 o'clock and its most: 1 kHz at eight levels 6 dB
//      apart (what comes out, and how bent), a phrase
// Each take begins with a beep at 2 kHz, by which the takes are found in the recording, and ends with two short
// beeps at 1320 Hz: set the next thing (the wrapper measure/models.py says what, in words, in the session's file).
//
//   modelmeter probe out.wav         writes the session to play (16 bits, one channel, 44.1 kHz), without the words
//   modelmeter plan                  the takes and the cues, a line each, for the wrapper
//   modelmeter read in.wav outdir    reads a recording: outdir/report.txt, band.csv, hiss.csv, saturate.csv, one
//                                    failure-model-NN.csv per take of part B, and every phrase as it came out
//
// The tools (files, spectra, following a tone) are tapemeter.cpp's.

#define TAPEMETER_AS_PART
#include "tapemeter.cpp"

namespace {

// ---- the session

enum { MODELS_A = 13, MODELS_B = 6, PLACES_C = 5, STEPS = 8 };
const int MODEL_B[MODELS_B] = { 1, 4, 7, 9, 11, 12 };
const char* const PLACE_C[PLACES_C] = { "its least", "9 o'clock", "12 o'clock", "3 o'clock", "its most" };
const char* const PLACE_SAID[PLACES_C] = { "Minimum", "neun Uhr", "zwölf Uhr", "drei Uhr", "Maximum" };
const char* const NUMBER_SAID[13] = { "aus", "eins", "zwei", "drei", "vier", "fünf", "sechs", "sieben", "acht", "neun", "zehn", "elf", "zwölf" };
const double START = 2.0, BEEP = 0.2, BEEP_HZ = 2000.0, CUE_HZ = 1320.0;
const double NOISE_AT = 0.5, NOISE = 4.0, NOISE_RMS = 0.07;
const double A_PHRASE_AT = 5.0, A_QUIET_AT = 8.5, A_QUIET = 4.0, A_END = 12.5;
const double B_TONES_AT = 0.5, B_TONES = 24.0, B_QUIET = 6.0, B_PHRASE_AT = 31.0, B_END = 37.5;
const double C_STAIRS_AT = 0.5, STEP = 1.0, STEP_SOUNDS = 0.9, STEP_TOP = 0.9, STEP_DB = 6.0, C_PHRASE_AT = 9.0, C_END = 12.5;
const double SET = 11.0, SET_MORE = 25.0;                 // from a cue's beeps to the next take: one thing to set, or three

struct Take {
    char part; int which;                                 // 'A', 'B', 'C'; the model, or the place of saturate
    double at, end;                                       // where it begins, and where its cue's beeps are
    std::string name, cue;                                // what it is; what is said after it: the next thing to set
};

std::vector<Take> session() {
    std::vector<Take> all;
    double at = START;
    auto add = [&](char part, int which, double lasts, const std::string& name) {
        Take t;
        t.part = part; t.which = which; t.at = at; t.end = at + lasts; t.name = name;
        all.push_back(t);
        at += lasts + SET;
    };
    for (int m = 0; m < MODELS_A; ++m) add('A', m, A_END, m ? "model " + std::to_string(m) + ", noise on" : std::string("model off, noise on"));
    at += SET_MORE - SET;
    for (int k = 0; k < MODELS_B; ++k) add('B', MODEL_B[k], B_END, "failure at 12 o'clock, model " + std::to_string(MODEL_B[k]));
    at += SET_MORE - SET;
    for (int k = 0; k < PLACES_C; ++k) add('C', k, C_END, std::string("saturate at ") + PLACE_C[k] + ", model off");
    for (size_t i = 0; i < all.size(); ++i) {
        if (i + 1 == all.size()) { all[i].cue = "Fertig."; continue; }
        const Take& next = all[i + 1];
        if (next.part == 'A') all[i].cue = std::string("Model ") + NUMBER_SAID[next.which];
        else if (next.part == 'B' && all[i].part == 'A') all[i].cue = std::string("Noise aus. Failure auf zwölf Uhr. Model ") + NUMBER_SAID[next.which];
        else if (next.part == 'B') all[i].cue = std::string("Model ") + NUMBER_SAID[next.which];
        else if (all[i].part == 'B') all[i].cue = "Failure auf Minimum. Model aus.";
        else all[i].cue = std::string("Saturate auf ") + PLACE_SAID[next.which];
    }
    return all;
}

double session_seconds() {
    std::vector<Take> all = session();
    return all.back().end + 4.0;
}

// Noise with as much in every octave (pink), the same every time: `seconds` of it at 44.1 kHz, rms NOISE_RMS.
std::vector<double> pink(double seconds) {
    size_t n = (size_t)(seconds * 44100.0);
    std::vector<double> out(n);
    unsigned seed = 0x13579bdfu;
    double b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0;
    for (size_t i = 0; i < n + 4410; ++i) {               // a tenth of a second for the filter to settle
        seed = seed * 1664525u + 1013904223u;
        double white = (double)(seed >> 8) / 8388608.0 - 1.0;
        b0 = 0.99886 * b0 + white * 0.0555179; b1 = 0.99332 * b1 + white * 0.0750759; b2 = 0.96900 * b2 + white * 0.1538520;
        b3 = 0.86650 * b3 + white * 0.3104856; b4 = 0.55000 * b4 + white * 0.5329522; b5 = -0.7616 * b5 - white * 0.0168980;
        double v = b0 + b1 + b2 + b3 + b4 + b5 + b6 + white * 0.5362;
        b6 = white * 0.115926;
        if (i >= 4410) out[i - 4410] = v;
    }
    double scale = NOISE_RMS / rms(out);
    size_t fade = 882;
    for (size_t i = 0; i < n; ++i) {
        double gain = i < fade ? 0.5 - 0.5 * std::cos(PI * (double)i / (double)fade) : n - i < fade ? 0.5 - 0.5 * std::cos(PI * (double)(n - i) / (double)fade) : 1.0;
        out[i] *= scale * gain;
    }
    return out;
}

// Something like music: chords of plucked notes, one every second and a half. `chords` of them.
std::vector<double> phrase(int chords) {
    static const double CHORD[4][5] = {
        { 110.00, 164.81, 220.00, 261.63, 329.63 }, { 87.31, 130.81, 220.00, 261.63, 349.23 },
        { 130.81, 196.00, 261.63, 329.63, 392.00 }, { 98.00, 146.83, 246.94, 293.66, 392.00 } };
    size_t n = (size_t)(1.5 * chords * 44100.0);
    std::vector<double> out(n, 0.0);
    for (int c = 0; c < chords; ++c) {
        for (int note = 0; note < 5; ++note) {
            size_t from = (size_t)((1.5 * c + 0.06 * note) * 44100.0);
            double hz = CHORD[c & 3][note];
            for (int h = 1; h <= 6; ++h) {
                double size = 0.09 / std::pow((double)h, 1.2), fall = 1.1 / std::sqrt((double)h), w = 2 * PI * hz * h / 44100.0;
                for (size_t i = from; i < n; ++i) {
                    double t = (double)(i - from) / 44100.0;
                    out[i] += size * (t < 0.005 ? t / 0.005 : 1.0) * std::exp(-t / fall) * std::sin(w * (double)(i - from));
                }
            }
        }
    }
    size_t fade = 2205;
    for (size_t i = 0; i < fade; ++i) out[n - 1 - i] *= (double)i / (double)fade;
    return out;
}

double step_level(int k) { return STEP_TOP * std::pow(10.0, -STEP_DB * (double)(STEPS - 1 - k) / 20.0); }

void lay(std::vector<double>* out, double at, const std::vector<double>& what) {
    size_t from = (size_t)(at * 44100.0);
    for (size_t i = 0; i < what.size() && from + i < out->size(); ++i) (*out)[from + i] += what[i];
}

std::vector<double> model_probe() {
    const double rate = 44100.0;
    std::vector<Take> all = session();
    std::vector<double> out((size_t)(session_seconds() * rate), 0.0);
    std::vector<double> noise = pink(NOISE), short_phrase = phrase(2), long_phrase = phrase(4);
    for (const Take& t : all) {
        tones(&out, rate, t.at, BEEP, BEEP_HZ, 0.1, 0.0, 0.0);
        if (t.part == 'A') {
            lay(&out, t.at + NOISE_AT, noise);
            lay(&out, t.at + A_PHRASE_AT, short_phrase);
        } else if (t.part == 'B') {
            tones(&out, rate, t.at + B_TONES_AT, B_TONES, TONE1, LEVEL1, TONE2, LEVEL2);
            lay(&out, t.at + B_PHRASE_AT, long_phrase);
        } else {
            for (int k = 0; k < STEPS; ++k) tones(&out, rate, t.at + C_STAIRS_AT + k * STEP, STEP_SOUNDS, 1000.0, step_level(k), 0.0, 0.0);
            lay(&out, t.at + C_PHRASE_AT, short_phrase);
        }
        tones(&out, rate, t.end, 0.08, CUE_HZ, 0.1, 0.0, 0.0);
        tones(&out, rate, t.end + 0.16, 0.08, CUE_HZ, 0.1, 0.0, 0.0);
    }
    return out;
}

// ---- reading

// The mean square of what lies in each band, with one window over the whole piece.
struct Bands { std::vector<double> centre, power; };

const double BAND_FIRST = 20.0;
enum { BANDS_AN_OCTAVE = 6, BANDS_MOST = 61 };

Bands bands_of(const std::vector<double>& piece_, double rate) {
    size_t n = 1;
    while (n < piece_.size()) n <<= 1;
    std::vector<cd> a(n, 0.0);
    double window = 0.0, m = mean(piece_);
    for (size_t i = 0; i < piece_.size(); ++i) {
        double w = 0.5 - 0.5 * std::cos(2 * PI * (double)i / (double)piece_.size());
        a[i] = (piece_[i] - m) * w;
        window += w * w;
    }
    fft(a);
    Bands b;
    double step = rate / (double)n;
    for (int k = 0; k < BANDS_MOST; ++k) {
        double centre = BAND_FIRST * std::pow(2.0, (double)k / BANDS_AN_OCTAVE);
        double from = centre * std::pow(2.0, -0.5 / BANDS_AN_OCTAVE), to = centre * std::pow(2.0, 0.5 / BANDS_AN_OCTAVE);
        if (to > 0.47 * rate) break;
        double sum = 0.0;
        for (size_t i = (size_t)(from / step) + 1; i <= (size_t)(to / step) && i < n / 2; ++i) sum += std::norm(a[i]) * 2.0;
        b.centre.push_back(centre);
        b.power.push_back(sum / (window * (double)n));    // the mean square in the band
    }
    return b;
}

// How strong the part at `hz` is in v[from ..from + count), as a sine's size, through a Hann window.
double part_at(const std::vector<double>& v, size_t from, size_t count, double hz, double rate) {
    double re = 0.0, im = 0.0, sum = 0.0;
    for (size_t i = 0; i < count && from + i < v.size(); ++i) {
        double w = 0.5 - 0.5 * std::cos(2 * PI * (double)i / (double)count), x = v[from + i] * w, p = 2 * PI * hz * (double)i / rate;
        re += x * std::cos(p); im += x * std::sin(p); sum += w;
    }
    return sum > 0.0 ? 2.0 * std::sqrt(re * re + im * im) / sum : 0.0;
}

// Where the session begins in the recording, in seconds (less than 0: the recording began later than the session):
// where the beeps at 2 kHz fit best.
double find_start(const std::vector<double>& x, double rate, const std::vector<Take>& all, double* fit) {
    size_t block = (size_t)(rate / 100.0), blocks = x.size() / block;
    std::vector<double> loud(blocks);
    double w = 2 * PI * BEEP_HZ / rate;
    for (size_t k = 0; k < blocks; ++k) {
        double re = 0.0, im = 0.0;
        for (size_t i = 0; i < block; ++i) { re += x[k * block + i] * std::cos(w * (double)i); im += x[k * block + i] * std::sin(w * (double)i); }
        loud[k] = 2.0 * std::sqrt(re * re + im * im) / (double)block;
    }
    double floor_ = percentile(loud, 0.5) + 1e-5;
    for (double& v : loud) v = std::log(1.0 + v / floor_);
    long first = -(long)(all.back().at * 100.0) + 100, last = (long)blocks;
    double best = -1.0; long best_at = 0;
    for (long off = first; off < last; ++off) {
        double sum = 0.0;
        for (const Take& t : all) {
            long k0 = off + (long)(t.at * 100.0 + 0.5);
            for (long j = 2; j < 18; ++j) if (k0 + j >= 0 && k0 + j < (long)blocks) sum += loud[(size_t)(k0 + j)];
            for (long j = -12; j < -2; ++j) if (k0 + j >= 0 && k0 + j < (long)blocks) sum -= 0.5 * loud[(size_t)(k0 + j)];   // quiet before it
        }
        if (sum > best) { best = sum; best_at = off; }
    }
    *fit = best / (double)(all.size() * 16);
    // Finer, by the first beep that lies in the recording: where 0.2 s at 2 kHz are loudest, by the millisecond.
    double start = (double)best_at / 100.0;
    for (const Take& t : all) {
        double at = start + t.at;
        if (at < 0.1 || (at + 0.5) * rate >= (double)x.size()) continue;
        double most = -1.0, most_at = at;
        for (int ms = -30; ms <= 30; ++ms) {
            double here = at + ms / 1000.0;
            double size = part_at(x, (size_t)(here * rate), (size_t)(BEEP * rate), BEEP_HZ, rate);
            if (size > most) { most = size; most_at = here; }
        }
        return most_at - t.at;
    }
    return start;
}

std::vector<double> cut(const std::vector<double>& x, double rate, double from, double seconds) {
    long a = (long)(from * rate), b = a + (long)(seconds * rate);
    if (a < 0) a = 0;
    if (b > (long)x.size()) b = (long)x.size();
    if (a >= b) return std::vector<double>();
    return std::vector<double>(x.begin() + a, x.begin() + b);
}

int read_models(const char* in, const std::string& dir) {
    Sound sound;
    std::string why;
    if (!read_wav(in, &sound, &why)) { std::fprintf(stderr, "%s: %s\n", in, why.c_str()); return 1; }
    double rate = sound.rate;
    std::vector<double> x(sound.side[0].begin(), sound.side[0].end());
    std::vector<double> other;
    if (sound.two) other.assign(sound.side[1].begin(), sound.side[1].end());
    std::vector<Take> all = session();
    double fit = 0.0, start = find_start(x, rate, all, &fit);
    FILE* f = std::fopen((dir + "/report.txt").c_str(), "w");
    if (!f) { std::fprintf(stderr, "cannot write into %s\n", dir.c_str()); return 1; }
    std::fprintf(f, "%s: %.1f s at %u Hz, %s. The session begins at %.3f s of it (the beeps fit with %.2f; under 1 the takes may be misplaced).\n",
                 in, (double)x.size() / rate, sound.rate, sound.two ? "two channels, the left one read" : "one channel", start, fit);
    std::printf("the session begins at %.3f s, fit %.2f\n", start, fit);

    // What went in: the noise's bands, as the session has them.
    Bands went = bands_of(cut(pink(NOISE), 44100.0, 0.1, NOISE - 0.2), 44100.0);
    std::vector<Bands> band(MODELS_A), hiss(MODELS_A);
    std::vector<double> hiss_all(MODELS_A, 0.0);

    std::fprintf(f, "\n==== A: the models' bands and their hiss ====\n");
    std::fprintf(f, "Bands: what came out against what went in, dB, by the sixth of an octave (band.csv); here every other one.\n");
    std::fprintf(f, "Hiss: the four seconds of nothing, dB under full scale (a full sine is -3), by the sixth of an octave (hiss.csv).\n");
    for (const Take& t : all) {
        if (t.part != 'A') continue;
        double at = start + t.at;
        std::vector<double> noise = cut(x, rate, at + NOISE_AT + 0.1, NOISE - 0.2), quiet = cut(x, rate, at + A_QUIET_AT + 0.6, A_QUIET - 0.9);
        if (noise.size() < (size_t)(rate * (NOISE - 0.3)) || quiet.size() < (size_t)rate) { std::fprintf(f, "\n== %s == not in the recording\n", t.name.c_str()); continue; }
        Bands out = bands_of(noise, rate), still = bands_of(quiet, rate);
        Bands gain = out;
        for (size_t k = 0; k < out.power.size(); ++k) {
            double clean = out.power[k] - still.power[k];
            if (clean < out.power[k] * 0.05) clean = out.power[k] * 0.05;   // the hiss is most of it: not to be told apart
            gain.power[k] = k < went.power.size() ? clean / went.power[k] : 0.0;
        }
        band[(size_t)t.which] = gain;
        hiss[(size_t)t.which] = still;
        hiss_all[(size_t)t.which] = rms(quiet);
        std::fprintf(f, "\n== %s == at %.1f s\n", t.name.c_str(), at);
        const Bands& off = band[0];
        std::fprintf(f, "  band, Hz:      ");
        for (size_t k = 0; k < gain.centre.size(); k += 2) std::fprintf(f, "%6.0f", gain.centre[k]);
        std::fprintf(f, "\n  out / in, dB:  ");
        for (size_t k = 0; k < gain.centre.size(); k += 2) std::fprintf(f, "%6.1f", 0.5 * db(gain.power[k]));
        if (t.which != 0 && !off.power.empty()) {
            std::fprintf(f, "\n  against off:   ");
            for (size_t k = 0; k < gain.centre.size() && k < off.power.size(); k += 2) std::fprintf(f, "%6.1f", 0.5 * (db(gain.power[k]) - db(off.power[k])));
        }
        std::fprintf(f, "\n  hiss, dB:      ");
        for (size_t k = 0; k < still.centre.size(); k += 2) std::fprintf(f, "%6.1f", 0.5 * db(still.power[k]));
        // How steady the hiss is, and whether something hums in it.
        std::vector<double> by_time;
        size_t piece_ = (size_t)(rate * 0.05);
        for (size_t i = 0; i + piece_ <= quiet.size(); i += piece_) by_time.push_back(rms(std::vector<double>(quiet.begin() + (long)i, quiet.begin() + (long)(i + piece_))));
        std::fprintf(f, "\n  hiss in all: %.1f dB under full scale; by the twentieth of a second: 10th %.1f, middle %.1f, 90th %.1f, most %.1f dB",
                     db(rms(quiet)), db(percentile(by_time, 0.1)), db(percentile(by_time, 0.5)), db(percentile(by_time, 0.9)), db(percentile(by_time, 1.0)));
        Spectrum fine = welch(quiet, rate, 32768);
        std::fprintf(f, "\n  lines under 1 kHz that stand 10 dB over their neighbours:");
        int lines = 0;
        for (size_t k = 8; k + 8 < fine.power.size() && (double)k * fine.step < 1000.0 && lines < 8; ++k) {
            double around = 0.0;
            for (size_t j = k - 8; j <= k + 8; ++j) if (j + 2 < k || j > k + 2) around += fine.power[j];
            around /= 12.0;
            if (fine.power[k] > 10.0 * around && fine.power[k] >= fine.power[k - 1] && fine.power[k] >= fine.power[k + 1]) {
                std::fprintf(f, " %.0f Hz (%.1f dB)", (double)k * fine.step, 0.5 * db((fine.power[k - 1] + fine.power[k] + fine.power[k + 1]) * fine.step));
                ++lines;
            }
        }
        if (!lines) std::fprintf(f, " none");
        std::fprintf(f, "\n");
        char name[64];
        std::snprintf(name, sizeof name, "/model-%02d-phrase.wav", t.which);
        write_wav16((dir + name).c_str(), cut(x, rate, at + A_PHRASE_AT - 0.1, 3.4), sound.rate);
    }
    for (int which = 0; which < 2; ++which) {
        FILE* c = std::fopen((dir + (which ? "/hiss.csv" : "/band.csv")).c_str(), "w");
        if (!c) continue;
        std::fprintf(c, "hz");
        for (int m = 0; m < MODELS_A; ++m) std::fprintf(c, m ? ",model %d" : ",off", m);
        std::fprintf(c, "\n");
        for (size_t k = 0; k < went.centre.size(); ++k) {
            std::fprintf(c, "%.1f", went.centre[k]);
            for (int m = 0; m < MODELS_A; ++m) {
                const Bands& b = which ? hiss[(size_t)m] : band[(size_t)m];
                if (k < b.power.size()) std::fprintf(c, ",%.2f", 0.5 * db(b.power[k])); else std::fprintf(c, ",");
            }
            std::fprintf(c, "\n");
        }
        std::fclose(c);
    }

    std::fprintf(f, "\n==== B: failure at 12 o'clock, by the model ====\n");
    for (const Take& t : all) {
        if (t.part != 'B') continue;
        double at = start + t.at;
        std::vector<double> sounding = cut(x, rate, at + B_TONES_AT, B_TONES), quiet = cut(x, rate, at + B_TONES_AT + B_TONES + 0.3, B_QUIET - 0.6);
        if (sounding.size() < (size_t)(rate * (B_TONES - 0.1))) { std::fprintf(f, "\n== %s == not in the recording\n", t.name.c_str()); continue; }
        std::fprintf(f, "\n== %s == at %.1f s\n", t.name.c_str(), at);
        Side side = measure(sounding, quiet, rate);
        Found got = describe(f, side, sound.two ? "left" : "the one channel");
        if (sound.two) {
            Side right = measure(cut(other, rate, at + B_TONES_AT, B_TONES), cut(other, rate, at + B_TONES_AT + B_TONES + 0.3, B_QUIET - 0.6), rate);
            std::fprintf(f, "  left with right: pitch goes together %.3f, loudness %.3f\n", together(side.one.pitch, right.one.pitch), together(side.one.loud, right.one.loud));
        }
        char name[64];
        std::snprintf(name, sizeof name, "/failure-model-%02d.csv", t.which);
        FILE* c = std::fopen((dir + name).c_str(), "w");
        if (c) {
            std::fprintf(c, "seconds,pitch1,loud1,pitch2,loud2,rest\n");
            for (size_t i = 0; i < side.one.pitch.size(); ++i)
                std::fprintf(c, "%.4f,%.5f,%.5f,%.5f,%.5f,%.2f\n", (double)i / side.rate, side.one.pitch[i], side.one.loud[i], side.two.pitch[i], side.two.loud[i], db(side.rest[i]));
            std::fclose(c);
        }
        std::snprintf(name, sizeof name, "/failure-model-%02d-phrase.wav", t.which);
        write_wav16((dir + name).c_str(), cut(x, rate, at + B_PHRASE_AT - 0.1, 6.4), sound.rate);
        std::printf("%s: drops %zu, snags %zu\n", t.name.c_str(), got.drops, got.snags);
    }

    std::fprintf(f, "\n==== C: saturate ====\n");
    std::fprintf(f, "1 kHz at eight levels. in: dB under the session's full scale. out: the tone as it came out, dB under the\n"
                    "recording's full scale. gain: out less in, against the same at saturate's least and the lowest level. 2nd to 5th:\n"
                    "harmonics, dB under the tone. rest: all that is neither, dB under the tone.\n");
    FILE* c = std::fopen((dir + "/saturate.csv").c_str(), "w");
    if (c) std::fprintf(c, "saturate,in_db,out_db,gain_db,h2_db,h3_db,h4_db,h5_db,rest_db\n");
    double base = 0.0;
    for (const Take& t : all) {
        if (t.part != 'C') continue;
        double at = start + t.at;
        if ((at + C_END) * rate > (double)x.size() || at < 0.0) { std::fprintf(f, "\n== %s == not in the recording\n", t.name.c_str()); continue; }
        std::fprintf(f, "\n== %s == at %.1f s\n      in     out    gain     2nd     3rd     4th     5th    rest\n", t.name.c_str(), at);
        for (int k = 0; k < STEPS; ++k) {
            size_t from = (size_t)((at + C_STAIRS_AT + k * STEP + 0.15) * rate), count = (size_t)(0.6 * rate);
            double hz = 1000.0, most = 0.0;
            for (double h = 990.0; h <= 1010.0; h += 0.5) { double size = part_at(x, from, count, h, rate); if (size > most) { most = size; hz = h; } }
            double h[6] = { 0, most, 0, 0, 0, 0 }, harmonics = most * most / 2.0;
            for (int n = 2; n <= 5; ++n) if (hz * n < 0.45 * rate) { h[n] = part_at(x, from, count, hz * n, rate); harmonics += h[n] * h[n] / 2.0; }
            std::vector<double> piece_ = cut(x, rate, (double)from / rate, 0.6);
            double all_ = rms(piece_), rest = std::sqrt(std::fmax(all_ * all_ - harmonics, most * most * 0.5e-10));   // -100 dB: nothing to tell
            double in_db = db(step_level(k)), out_db = db(most);
            if (t.which == 0 && k == 0) base = out_db - in_db;
            std::fprintf(f, "  %6.1f  %6.1f  %6.1f  %6.1f  %6.1f  %6.1f  %6.1f  %6.1f\n", in_db, out_db, out_db - in_db - base,
                         db(h[2] / most), db(h[3] / most), db(h[4] / most), db(h[5] / most), db(rest / (most / std::sqrt(2.0))));
            if (c) std::fprintf(c, "%s,%.1f,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f,%.1f\n", PLACE_C[t.which], in_db, out_db, out_db - in_db - base,
                                db(h[2] / most), db(h[3] / most), db(h[4] / most), db(h[5] / most), db(rest / (most / std::sqrt(2.0))));
        }
        char name[64];
        std::snprintf(name, sizeof name, "/saturate-%d-phrase.wav", t.which);
        write_wav16((dir + name).c_str(), cut(x, rate, at + C_PHRASE_AT - 0.1, 3.4), sound.rate);
    }
    if (c) std::fclose(c);
    std::fclose(f);
    std::printf("report: %s/report.txt\n", dir.c_str());
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 3 && std::strcmp(argv[1], "probe") == 0) {
        std::vector<double> out = model_probe();
        if (!write_wav16(argv[2], out, 44100)) { std::fprintf(stderr, "cannot write %s\n", argv[2]); return 1; }
        std::printf("%s: %.0f s, %zu takes\n", argv[2], (double)out.size() / 44100.0, session().size());
        return 0;
    }
    if (argc == 2 && std::strcmp(argv[1], "plan") == 0) {
        std::vector<Take> all = session();
        for (size_t i = 0; i < all.size(); ++i) {
            double next = i + 1 < all.size() ? all[i + 1].at : session_seconds();
            std::printf("take\t%.2f\t%.2f\t%c\t%d\t%s\n", all[i].at, next, all[i].part, all[i].which, all[i].name.c_str());
            std::printf("cue\t%.2f\t%.2f\t%s\n", all[i].end + 0.45, next - all[i].end - 0.45, all[i].cue.c_str());
        }
        return 0;
    }
    if (argc == 4 && std::strcmp(argv[1], "read") == 0) return read_models(argv[2], argv[3]);
    std::fprintf(stderr, "modelmeter probe out.wav | plan | read in.wav outdir\n");
    return 2;
}
