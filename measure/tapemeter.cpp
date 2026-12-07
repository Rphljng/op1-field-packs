// tapemeter: what does a tape effect do to two steady tones?
//
// A pedal (or genloss itself) gets a session of thirteen takes: 50 seconds of two tones (1 kHz and 5.5 kHz), ten
// seconds of nothing, a double beep, twenty seconds to set the next thing. This program finds the takes in the
// recording and follows both tones through each: where the pitch goes, where the loudness goes, what is left when
// the tones are taken away. Out of that come numbers for wow, flutter, drops, snags, crinkles and noise.
//
//   tapemeter probe out.wav          writes the session to play (16 bits, one channel, 44.1 kHz)
//   tapemeter read in.wav outdir     reads a recording: outdir/report.txt and one take-NN.csv per take
//   tapemeter self                   checks the measuring on signals whose wow, drop and snag are known
//
// Reads PCM of 16, 24 or 32 bits and 32-bit float, one or two channels, at any rate.

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace {

typedef std::complex<double> cd;

const double PI = 3.14159265358979323846;
const double TONE1 = 1000.0, TONE2 = 5500.0;
const double LEVEL1 = 0.178, LEVEL2 = 0.089;            // 15 and 21 dB under full scale
const double LEAD = 5.0, SOUNDING = 50.0, QUIET = 10.0, PAUSE = 20.0;
const double EDGE = 0.5;                                // left out at both ends of a take
enum { TAKES = 13 };
const char* const TAKE[TAKES] = {
    "all at least, model off",
    "wow at 9 o'clock", "wow at 12", "wow at 3", "wow at most",
    "flutter at 9 o'clock", "flutter at 12", "flutter at 3", "flutter at most",
    "failure at 12", "failure at most", "failure at most, drops bypassed", "failure at most, drops and snags bypassed",
};

// ---- files

struct Sound { std::vector<float> side[2]; unsigned rate = 44100; bool two = false; };

unsigned word_at(const std::vector<unsigned char>& b, size_t at, unsigned bytes) {
    unsigned v = 0;
    for (unsigned i = 0; i < bytes; ++i) v |= (unsigned)b[at + i] << (8 * i);
    return v;
}

bool read_wav(const char* path, Sound* sound, std::string* why) {
    FILE* f = std::fopen(path, "rb");
    if (!f) { *why = "cannot open it"; return false; }
    std::vector<unsigned char> b;
    static unsigned char chunk[1 << 20];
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
            if (format == 0xfffe && bytes >= 26) format = word_at(b, at + 32, 2);
        } else if (std::memcmp(&b[at], "data", 4) == 0) {
            data_at = at + 8;
            data_bytes = bytes;
        }
        at += 8 + bytes + (bytes & 1);
    }
    bool pcm = format == 1 && (bits == 16 || bits == 24 || bits == 32), real = format == 3 && bits == 32;
    if (!data_at || channels < 1 || channels > 2 || !(pcm || real) || sound->rate < 8000) { *why = "needs PCM of 16, 24 or 32 bits or 32-bit float, one or two channels"; return false; }
    unsigned each = bits / 8;
    size_t frames = data_bytes / (each * channels);
    sound->two = channels == 2;
    for (unsigned c = 0; c < channels; ++c) sound->side[c].resize(frames);
    for (size_t i = 0; i < frames; ++i) {
        for (unsigned c = 0; c < channels; ++c) {
            unsigned raw = word_at(b, data_at + (i * channels + c) * each, each);
            float v;
            if (real) std::memcpy(&v, &raw, 4);
            else v = (float)((double)(int)(raw << (32 - bits)) / 2147483648.0);
            sound->side[c][i] = v;
        }
    }
    return true;
}

bool write_wav16(const char* path, const std::vector<double>& one, unsigned rate) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    unsigned frames = (unsigned)one.size(), bytes = frames * 2;
    unsigned char head[44];
    auto put = [&](unsigned at, unsigned v, unsigned n) { for (unsigned i = 0; i < n; ++i) head[at + i] = (unsigned char)(v >> (8 * i)); };
    std::memcpy(head, "RIFF", 4); put(4, 36 + bytes, 4); std::memcpy(head + 8, "WAVEfmt ", 8); put(16, 16, 4);
    put(20, 1, 2); put(22, 1, 2); put(24, rate, 4); put(28, rate * 2, 4); put(32, 2, 2); put(34, 16, 2);
    std::memcpy(head + 36, "data", 4); put(40, bytes, 4);
    std::fwrite(head, 1, sizeof head, f);
    std::vector<unsigned char> out(bytes);
    unsigned seed = 0x2545f491u;
    for (unsigned i = 0; i < frames; ++i) {
        seed = seed * 1664525u + 1013904223u; double a = (double)(seed >> 8) / 16777216.0;
        seed = seed * 1664525u + 1013904223u; double b = (double)(seed >> 8) / 16777216.0;
        long v = std::lrint(one[i] * 32767.0 + a - b);      // dithered: the rounding leaves no tones of its own
        v = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
        out[(size_t)i * 2] = (unsigned char)v; out[(size_t)i * 2 + 1] = (unsigned char)((unsigned long)v >> 8);
    }
    bool good = std::fwrite(&out[0], 1, out.size(), f) == out.size();
    return std::fclose(f) == 0 && good;
}

// ---- the session to play

void tones(std::vector<double>* out, double rate, double from, double seconds, double f1, double a1, double f2, double a2) {
    size_t start = (size_t)(from * rate), frames = (size_t)(seconds * rate), fade = (size_t)(0.02 * rate);
    for (size_t i = 0; i < frames && start + i < out->size(); ++i) {
        double t = (double)i / rate, gain = 1.0;
        if (i < fade) gain = 0.5 - 0.5 * std::cos(PI * (double)i / (double)fade);
        if (frames - i < fade) gain = 0.5 - 0.5 * std::cos(PI * (double)(frames - i) / (double)fade);
        (*out)[start + i] += gain * (a1 * std::sin(2 * PI * f1 * t) + a2 * std::sin(2 * PI * f2 * t));
    }
}

std::vector<double> probe(double rate) {
    const double each = SOUNDING + QUIET + PAUSE;
    std::vector<double> out((size_t)((LEAD + TAKES * each) * rate), 0.0);
    tones(&out, rate, 1.0, 0.25, 2000.0, 0.1, 0.0, 0.0);                       // one beep: it starts
    for (int k = 0; k < TAKES; ++k) {
        double at = LEAD + k * each;
        tones(&out, rate, at, SOUNDING, TONE1, LEVEL1, TONE2, LEVEL2);
        if (k + 1 < TAKES) {                                                   // two beeps: set the next thing
            tones(&out, rate, at + SOUNDING + QUIET, 0.12, 2000.0, 0.1, 0.0, 0.0);
            tones(&out, rate, at + SOUNDING + QUIET + 0.25, 0.12, 2000.0, 0.1, 0.0, 0.0);
        } else {
            tones(&out, rate, at + SOUNDING + QUIET, 1.0, 2000.0, 0.1, 0.0, 0.0);   // a long one: done
        }
    }
    return out;
}

// ---- small tools

double percentile(std::vector<double> v, double p) {
    if (v.empty()) return 0.0;
    size_t at = (size_t)(p * (double)(v.size() - 1) + 0.5);
    std::nth_element(v.begin(), v.begin() + (long)at, v.end());
    return v[at];
}

double rms(const std::vector<double>& v) {
    if (v.empty()) return 0.0;
    double sum = 0.0;
    for (double x : v) sum += x * x;
    return std::sqrt(sum / (double)v.size());
}

double mean(const std::vector<double>& v) {
    double sum = 0.0;
    for (double x : v) sum += x;
    return v.empty() ? 0.0 : sum / (double)v.size();
}

double kurtosis(const std::vector<double>& v) {
    double m = mean(v), two = 0.0, four = 0.0;
    for (double x : v) { double d = x - m; two += d * d; four += d * d * d * d; }
    if (v.empty() || two <= 0.0) return 0.0;
    two /= (double)v.size(); four /= (double)v.size();
    return four / (two * two);
}

double together(const std::vector<double>& a, const std::vector<double>& b, long lag = 0) {   // correlation, b late by lag
    double ma = mean(a), mb = mean(b), ab = 0.0, aa = 0.0, bb = 0.0;
    for (long i = 0; i < (long)a.size(); ++i) {
        long j = i + lag;
        if (j < 0 || j >= (long)b.size()) continue;
        ab += (a[(size_t)i] - ma) * (b[(size_t)j] - mb); aa += (a[(size_t)i] - ma) * (a[(size_t)i] - ma); bb += (b[(size_t)j] - mb) * (b[(size_t)j] - mb);
    }
    return aa > 0.0 && bb > 0.0 ? ab / std::sqrt(aa * bb) : 0.0;
}

double db(double ratio) { return ratio > 1e-12 ? 20.0 * std::log10(ratio) : -240.0; }

// Three running means around each point, each `len` long (made odd): a soft low-pass with no delay.
std::vector<double> slow(const std::vector<double>& v, int len) {
    int half = len / 2 < 1 ? 1 : len / 2;
    std::vector<double> a = v, b(v.size());
    long n = (long)v.size();
    for (int pass = 0; pass < 3; ++pass) {
        std::vector<double> sum((size_t)n + 1, 0.0);
        for (long i = 0; i < n; ++i) sum[(size_t)i + 1] = sum[(size_t)i] + a[(size_t)i];
        for (long i = 0; i < n; ++i) {
            long lo = i - half < 0 ? 0 : i - half, hi = i + half + 1 > n ? n : i + half + 1;
            b[(size_t)i] = (sum[(size_t)hi] - sum[(size_t)lo]) / (double)(hi - lo);
        }
        a.swap(b);
    }
    return a;
}

std::vector<double> less(const std::vector<double>& a, const std::vector<double>& b) {
    std::vector<double> out(a.size());
    for (size_t i = 0; i < a.size(); ++i) out[i] = a[i] - b[i];
    return out;
}

void fft(std::vector<cd>& a) {
    size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        cd turn = std::polar(1.0, -2 * PI / (double)len);
        for (size_t i = 0; i < n; i += len) {
            cd w = 1.0;
            for (size_t k = 0; k < len / 2; ++k) {
                cd u = a[i + k], v = a[i + k + len / 2] * w;
                a[i + k] = u + v; a[i + k + len / 2] = u - v;
                w *= turn;
            }
        }
    }
}

// Power by frequency: power[k] * step, summed over a band, is that band's share of the variance.
struct Spectrum { std::vector<double> power; double step = 1.0; };

Spectrum welch(const std::vector<double>& v, double rate, size_t most) {
    size_t n = most;
    while (n > 64 && n * 3 > v.size() * 2) n >>= 1;
    Spectrum s;
    s.power.assign(n / 2 + 1, 0.0);
    s.step = rate / (double)n;
    if (v.size() < n) return s;
    double m = mean(v), window = 0.0;
    std::vector<double> hann(n);
    for (size_t i = 0; i < n; ++i) { hann[i] = 0.5 - 0.5 * std::cos(2 * PI * (double)i / (double)n); window += hann[i] * hann[i]; }
    size_t count = 0;
    std::vector<cd> a(n);
    for (size_t at = 0; at + n <= v.size(); at += n / 2, ++count) {
        for (size_t i = 0; i < n; ++i) a[i] = (v[at + i] - m) * hann[i];
        fft(a);
        for (size_t k = 0; k <= n / 2; ++k) s.power[k] += std::norm(a[k]) * (k == 0 || k == n / 2 ? 1.0 : 2.0);
    }
    for (double& p : s.power) p /= (double)count * window * rate;
    return s;
}

double band(const Spectrum& s, double from, double to) {       // rms of what lies in the band
    double sum = 0.0;
    for (size_t k = 1; k < s.power.size(); ++k) {
        double f = (double)k * s.step;
        if (f >= from && f < to) sum += s.power[k] * s.step;
    }
    return std::sqrt(sum);
}

double strongest(const Spectrum& s, double from, double to) {  // where power per octave is greatest, smoothed a little
    double best = -1.0, at = 0.0;
    for (size_t k = 2; k + 2 < s.power.size(); ++k) {
        double f = (double)k * s.step;
        if (f < from || f >= to) continue;
        double p = (s.power[k - 1] + s.power[k] + s.power[k + 1]) * f;
        if (p > best) { best = p; at = f; }
    }
    return at;
}

// ---- following one tone

// Four running means over a complex signal, the delay taken out: what is left is the tone's own neighbourhood,
// moved down to zero.
std::vector<cd> narrow(const std::vector<cd>& in, int len) {
    std::vector<cd> a = in, b(in.size());
    for (int pass = 0; pass < 4; ++pass) {
        cd sum = 0.0;
        for (size_t n = 0; n < a.size(); ++n) {
            sum += a[n];
            if (n >= (size_t)len) sum -= a[n - (size_t)len];
            b[n] = sum / (double)len;
        }
        a.swap(b);
    }
    size_t late = 2 * (size_t)(len - 1);
    for (size_t n = 0; n < a.size(); ++n) b[n] = a[std::min(n + late, a.size() - 1)];
    return b;
}

struct Track {
    std::vector<double> pitch;       // off the tone, in percent, one value per step
    std::vector<double> loud;        // against the level, 1 is the usual
    double level = 0.0;              // the usual height of the tone
    double off = 0.0;                // the usual distance from the nominal pitch, percent (taken out of pitch)
};

// Follows the tone in x and takes it out of x. `len` sets how wide the neighbourhood is (rate / len is the first
// place nothing passes), `step` how many frames make one value.
Track follow(std::vector<double>* x, double rate, double tone, int len, int step) {
    size_t n = x->size();
    std::vector<cd> z(n);
    double w = 2 * PI * tone / rate;
    for (size_t i = 0; i < n; ++i) z[i] = (*x)[i] * std::polar(1.0, -w * (double)i);
    z = narrow(z, len);
    std::vector<double> high(n);
    for (size_t i = 0; i < n; ++i) high[i] = 2.0 * std::abs(z[i]);
    Track t;
    {
        std::vector<double> some;
        for (size_t i = n / 20; i < n - n / 20; i += 16) some.push_back(high[i]);
        t.level = percentile(some, 0.5);
    }
    size_t values = n / (size_t)step;
    t.pitch.assign(values, 0.0);
    t.loud.assign(values, 0.0);
    double last = 0.0;
    for (size_t k = 0; k < values; ++k) {
        double turn = 0.0, weight = 0.0, sum = 0.0;
        for (size_t i = k * (size_t)step; i < (k + 1) * (size_t)step; ++i) {
            sum += high[i];
            if (i == 0) continue;
            double wgt = high[i] * high[i - 1];
            turn += wgt * std::arg(z[i] * std::conj(z[i - 1]));
            weight += wgt;
        }
        t.loud[k] = t.level > 0.0 ? sum / (double)step / t.level : 0.0;
        if (weight > 0.0 && t.loud[k] > 0.05) last = turn / weight * rate / (2 * PI * tone) * 100.0;
        t.pitch[k] = last;                                  // through a drop the pitch stays where it was
    }
    t.off = percentile(t.pitch, 0.5);
    for (double& p : t.pitch) p -= t.off;
    for (size_t i = 0; i < n; ++i) (*x)[i] -= 2.0 * (z[i] * std::polar(1.0, w * (double)i)).real();
    return t;
}

struct Side {
    Track one, two;
    std::vector<double> rest;        // what is left without the tones, rms per step, against tone one's level
    std::vector<double> left_over;   // the same, every frame
    std::vector<double> silent;      // the quiet stretch, rms per step, against tone one's level
    std::vector<double> silence;     // the quiet stretch, every frame
    double rate = 1000.0;            // values a second
    double frames = 44100.0;         // frames a second
};

std::vector<double> per_step(const std::vector<double>& x, int step, double level) {
    std::vector<double> out(x.size() / (size_t)step);
    for (size_t k = 0; k < out.size(); ++k) {
        double sum = 0.0;
        for (size_t i = k * (size_t)step; i < (k + 1) * (size_t)step; ++i) sum += x[i] * x[i];
        out[k] = level > 0.0 ? std::sqrt(sum / (double)step) / (level / std::sqrt(2.0)) : 0.0;
    }
    return out;
}

Side measure(const std::vector<double>& sounding, const std::vector<double>& quiet, double rate) {
    Side s;
    int step = (int)(rate / 1000.0 + 0.5);
    s.frames = rate;
    s.rate = rate / (double)step;
    std::vector<double> x = sounding;
    s.one = follow(&x, rate, TONE1, (int)(rate / 1000.0 + 0.5), step);
    s.two = follow(&x, rate, TONE2, (int)(rate / 3000.0 + 0.5), step);
    s.rest = per_step(x, step, s.one.level);
    s.left_over.swap(x);
    s.silence = quiet;
    s.silent = per_step(quiet, step, s.one.level);
    return s;
}

// ---- telling it

std::vector<double> inner(const std::vector<double>& v, double rate) {      // without the ends
    size_t cut = (size_t)(EDGE * rate);
    if (v.size() <= 2 * cut + 8) return v;
    return std::vector<double>(v.begin() + (long)cut, v.end() - (long)cut);
}

const double BANDS[] = { 0.1, 0.2, 0.35, 0.5, 0.7, 1, 1.4, 2, 2.8, 4, 5.6, 8, 11, 16, 22, 32, 45, 64, 90, 128, 180, 250 };

void by_band(FILE* f, const char* name, const std::vector<double>& v, double rate, const char* unit) {
    Spectrum s = welch(v, rate, 16384);
    std::fprintf(f, "    %s by band, rms %s:", name, unit);
    for (size_t i = 0; i + 1 < sizeof BANDS / sizeof BANDS[0]; ++i) {
        if (i % 7 == 0) std::fprintf(f, "\n     ");
        std::fprintf(f, " %g-%g Hz %.4f |", BANDS[i], BANDS[i + 1], band(s, BANDS[i], BANDS[i + 1]));
    }
    std::fprintf(f, "\n    strongest (power an octave): slow %.2f Hz, fast %.1f Hz\n", strongest(s, 0.1, 4.0), strongest(s, 4.0, 250.0));
}

void bursts(FILE* f, const char* name, const std::vector<double>& level, double rate) {
    if (level.size() < 16) { std::fprintf(f, "    %s: too short\n", name); return; }
    double floor = percentile(level, 0.5), limit = floor * 4.0;       // 12 dB over the usual
    size_t gap = (size_t)(0.005 * rate);
    std::vector<double> lasting, peaks;
    for (size_t i = 0; i < level.size();) {
        if (level[i] <= limit) { ++i; continue; }
        size_t end = i, quiet = 0;
        double peak = 0.0;
        for (size_t j = i; j < level.size() && quiet <= gap; ++j) {
            if (level[j] > limit) { end = j; quiet = 0; if (level[j] > peak) peak = level[j]; } else ++quiet;
        }
        lasting.push_back((double)(end - i + 1) / rate * 1000.0);
        peaks.push_back(db(peak));
        i = end + 1;
    }
    std::fprintf(f, "    %s: usual %.1f dB, 90th %.1f dB, 99th %.1f dB, loudest %.1f dB; bursts (12 dB over the usual): %zu in %.1f s",
                 name, db(floor), db(percentile(level, 0.9)), db(percentile(level, 0.99)), db(percentile(level, 1.0)), lasting.size(), (double)level.size() / rate);
    if (!lasting.empty())
        std::fprintf(f, ", lasting %.1f / %.1f / %.1f ms, peaks %.1f / %.1f / %.1f dB", percentile(lasting, 0.1), percentile(lasting, 0.5), percentile(lasting, 0.9),
                     percentile(peaks, 0.1), percentile(peaks, 0.5), percentile(peaks, 1.0));
    std::fprintf(f, "\n");
}

void by_octave(FILE* f, const char* name, const std::vector<double>& x, double rate, double level) {
    Spectrum s = welch(x, rate, 4096);
    std::fprintf(f, "    %s by octave, dB against the 1 kHz tone:", name);
    for (double from = 44.0; from < rate / 2.0; from *= 2.0) {
        double to = from * 2.0 < rate / 2.0 ? from * 2.0 : rate / 2.0;
        std::fprintf(f, " %.0f-%.0f: %.1f |", from, to, db(band(s, from, to) / (level / std::sqrt(2.0))));
    }
    std::fprintf(f, "\n");
}

struct Found { size_t drops = 0, snags = 0; double deepest = 0.0, highest = 0.0; };

Found describe(FILE* f, const Side& s, const char* name) {
    Found found;
    double r = s.rate;
    std::vector<double> pitch = inner(s.one.pitch, r), loud = inner(s.one.loud, r);
    std::vector<double> pitch2 = inner(s.two.pitch, r), loud2 = inner(s.two.loud, r);
    double seconds = (double)pitch.size() / r;
    std::fprintf(f, "  %s\n", name);
    std::fprintf(f, "    1 kHz at %.1f dB of full scale, off its pitch by %+.4f %%; 5.5 kHz %.1f dB under it (%.1f dB when played)\n",
                 db(s.one.level), s.one.off, db(s.one.level / (s.two.level > 0 ? s.two.level : 1e-12)), db(LEVEL1 / LEVEL2));

    // pitch
    std::vector<double> wow = slow(pitch, (int)(0.08 * r) | 1), fast = less(pitch, wow);
    double most = 0.0;
    for (double p : pitch) if (std::fabs(p) > most) most = std::fabs(p);
    std::fprintf(f, "    pitch: rms %.4f %%, from %.3f to %+.3f %% (0.5th to 99.5th), most %.3f %% (%.1f cents), kurtosis %.2f\n",
                 rms(pitch), percentile(pitch, 0.005), percentile(pitch, 0.995), most, 1200.0 * std::log2(1.0 + most / 100.0), kurtosis(pitch));
    {
        std::vector<double> lasting, reaching;
        size_t since = 0;
        double peak = 0.0;
        for (size_t i = 1; i < wow.size(); ++i) {
            if (std::fabs(wow[i]) > peak) peak = std::fabs(wow[i]);
            if ((wow[i] >= 0.0) != (wow[i - 1] >= 0.0)) {
                if (since) { lasting.push_back((double)(i - since) / r); reaching.push_back(peak); }
                since = i; peak = 0.0;
            }
        }
        std::fprintf(f, "    slow part (under about 3 Hz): rms %.4f %%, kurtosis %.2f; half waves: %zu in %.0f s", rms(wow), kurtosis(wow), lasting.size(), seconds);
        if (lasting.size() >= 3)
            std::fprintf(f, ", lasting %.2f / %.2f / %.2f s (10th, 50th, 90th), reaching %.3f / %.3f / %.3f %%",
                         percentile(lasting, 0.1), percentile(lasting, 0.5), percentile(lasting, 0.9), percentile(reaching, 0.1), percentile(reaching, 0.5), percentile(reaching, 0.9));
        std::fprintf(f, "\n");
        std::vector<double> quarter;
        size_t each = (size_t)(0.25 * r);
        for (size_t at = 0; at + each <= fast.size(); at += each) quarter.push_back(rms(std::vector<double>(fast.begin() + (long)at, fast.begin() + (long)(at + each))));
        std::fprintf(f, "    fast part: rms %.4f %%, kurtosis %.2f; by quarter second %.4f / %.4f / %.4f %%\n", rms(fast), kurtosis(fast),
                     percentile(quarter, 0.1), percentile(quarter, 0.5), percentile(quarter, 0.9));
    }
    by_band(f, "pitch", pitch, r, "%");

    // loudness
    std::vector<double> swell = slow(loud, (int)(0.08 * r) | 1), shake = less(loud, swell);
    std::fprintf(f, "    loudness: from %.2f to %+.2f dB (0.5th to 99.5th), least %.1f dB; slow part rms %.2f %%, fast part rms %.2f %%\n",
                 db(percentile(loud, 0.005)), db(percentile(loud, 0.995)), db(percentile(loud, 0.0)), rms(less(swell, std::vector<double>(swell.size(), mean(swell)))) * 100.0, rms(shake) * 100.0);
    {
        std::vector<double> percent(loud.size());
        for (size_t i = 0; i < loud.size(); ++i) percent[i] = loud[i] * 100.0;
        by_band(f, "loudness", percent, r, "% of the level");
        double best = 0.0; long best_lag = 0;
        for (long lag = -40; lag <= 40; ++lag) { double c = together(fast, shake, lag); if (std::fabs(c) > std::fabs(best)) { best = c; best_lag = lag; } }
        std::fprintf(f, "    loudness with pitch: slow parts %.2f, fast parts %.2f at once, %.2f with loudness %.0f ms late\n",
                     together(wow, swell), together(fast, shake), best, (double)best_lag / r * 1000.0);
        std::vector<double> tenth;
        std::vector<double> crumble = less(loud, slow(loud, (int)(0.011 * r) | 1));        // above about 30 Hz
        size_t each = (size_t)(0.1 * r);
        for (size_t at = 0; at + each <= crumble.size(); at += each) tenth.push_back(rms(std::vector<double>(crumble.begin() + (long)at, crumble.begin() + (long)(at + each))) * 100.0);
        std::fprintf(f, "    crumble (loudness above about 30 Hz), by tenth of a second: %.3f / %.3f / %.3f / %.3f %% (50th, 90th, 99th, most)\n",
                     percentile(tenth, 0.5), percentile(tenth, 0.9), percentile(tenth, 0.99), percentile(tenth, 1.0));
    }
    std::fprintf(f, "    5.5 kHz against 1 kHz: pitch goes together %.3f, size %.2f; loudness goes together %.3f, size of the fast part %.2f\n",
                 together(pitch, pitch2), rms(pitch2) / (rms(pitch) > 0 ? rms(pitch) : 1e-12), together(loud, loud2),
                 rms(less(loud2, slow(loud2, (int)(0.08 * r) | 1))) / (rms(shake) > 0 ? rms(shake) : 1e-12));

    // drops: the loudness under -3 dB
    {
        std::vector<double> a = slow(loud, 3);
        std::vector<double> lasting, depth;
        std::string list;
        for (size_t i = 1; i < a.size(); ++i) {
            if (!(a[i] < 0.708 && a[i - 1] >= 0.708)) continue;
            size_t end = i, low = i;
            while (end < a.size() && a[end] < 0.708) { if (a[end] < a[low]) low = end; ++end; }
            double floor = a[low] + 0.1 * (0.9 - a[low]);
            size_t top = i; while (top > 0 && a[top] < 0.9) --top;
            size_t down = i; while (down < low && a[down] > floor) ++down;
            size_t up = low; while (up < a.size() && a[up] <= floor) ++up;
            size_t back = up; while (back < a.size() && a[back] < 0.9) ++back;
            lasting.push_back((double)(end - i) / r * 1000.0);
            depth.push_back(db(a[low]));
            if (lasting.size() <= 30) {
                char line[200];
                std::snprintf(line, sizeof line, "      at %.2f s: %.0f ms under -3 dB, down to %.1f dB (5.5 kHz: %.1f dB), falls in %.0f ms, stays down %.0f ms, comes back in %.0f ms\n",
                              (double)i / r + EDGE, (double)(end - i) / r * 1000.0, db(a[low]), db(loud2[low] > 1e-6 ? loud2[low] : 1e-6),
                              (double)(down - top) / r * 1000.0, (double)(up - down) / r * 1000.0, (double)(back - up) / r * 1000.0);
                list += line;
            }
            i = end;
        }
        found.drops = lasting.size();
        std::fprintf(f, "    drops (under -3 dB): %zu in %.0f s", lasting.size(), seconds);
        if (!lasting.empty()) {
            found.deepest = percentile(depth, 0.0);
            std::fprintf(f, ", lasting %.0f / %.0f / %.0f ms (10th, 50th, 90th), down to %.1f / %.1f / %.1f dB (50th, 10th, deepest)",
                         percentile(lasting, 0.1), percentile(lasting, 0.5), percentile(lasting, 0.9), percentile(depth, 0.5), percentile(depth, 0.1), percentile(depth, 0.0));
        }
        std::fprintf(f, "\n%s", list.c_str());
    }

    // snags: the pitch far from where it has been
    {
        std::vector<double> been = slow(pitch, (int)(0.1 * r) | 1), sudden = less(pitch, been);
        std::vector<double> size(sudden.size());
        for (size_t i = 0; i < sudden.size(); ++i) size[i] = std::fabs(sudden[i]);
        double sigma = 1.4826 * percentile(size, 0.5), limit = 8.0 * sigma > 0.3 ? 8.0 * sigma : 0.3;
        size_t gap = (size_t)(0.02 * r), before = (size_t)(0.06 * r), longest = (size_t)(2.0 * r);
        std::vector<double> lasting, peaks, v(pitch.size(), 0.0);
        std::string list;
        size_t ups = 0, listed = 0;
        for (size_t i = 0; i < pitch.size();) {
            if (size[i] <= limit) { ++i; continue; }
            size_t from = i; while (from > 0 && size[from - 1] > limit / 2) --from;
            double base = been[from > before ? from - before : 0];       // where the pitch was just before
            size_t end = i, quiet = 0;
            for (size_t j = i; j < pitch.size() && quiet <= gap && j - from < longest; ++j) { if (size[j] > limit / 2) { end = j; quiet = 0; } else ++quiet; }
            size_t top = from, bottom = from;
            double moved = 0.0;
            for (size_t j = from; j <= end; ++j) { v[j] = pitch[j] - base; if (v[j] > v[top]) top = j; if (v[j] < v[bottom]) bottom = j; moved += v[j] / 100.0 / r * 1000.0; }
            double peak = std::fabs(v[top]) > std::fabs(v[bottom]) ? v[top] : v[bottom];
            size_t where = std::fabs(v[top]) > std::fabs(v[bottom]) ? top : bottom;
            bool dropped = loud[where] < 0.5;                 // at the edge of a drop the pitch cannot be read well
            if (!dropped) {
                if (peak > 0) ++ups;
                lasting.push_back((double)(end - from + 1) / r * 1000.0);
                peaks.push_back(std::fabs(peak));
            }
            if (++listed <= 40) {
                char line[260];
                std::snprintf(line, sizeof line, "      at %.2f s: %.0f ms, up to %+.2f %% after %.0f ms, down to %+.2f %% after %.0f ms, the sound moved by %+.2f ms, loudness there %.1f dB%s\n",
                              (double)from / r + EDGE, (double)(end - from + 1) / r * 1000.0, v[top], (double)(top - from) / r * 1000.0, v[bottom], (double)(bottom - from) / r * 1000.0,
                              -moved, db(loud[where] > 1e-6 ? loud[where] : 1e-6), dropped ? "  (in a drop: not counted)" : "");
                list += line;
            }
            i = end + 1;
        }
        found.snags = lasting.size();
        std::fprintf(f, "    snags (pitch over %.2f %% from where it has been): %zu in %.0f s", limit, lasting.size(), seconds);
        if (!lasting.empty()) {
            found.highest = percentile(peaks, 1.0);
            std::fprintf(f, ", %zu of them upward, lasting %.0f / %.0f / %.0f ms, reaching %.2f / %.2f / %.2f %% (10th, 50th, most)",
                         ups, percentile(lasting, 0.1), percentile(lasting, 0.5), percentile(lasting, 0.9), percentile(peaks, 0.1), percentile(peaks, 0.5), percentile(peaks, 1.0));
        }
        std::fprintf(f, "\n%s", list.c_str());
    }

    // what is not the tones
    bursts(f, "left over beside the tones, against the 1 kHz tone", inner(s.rest, r), r);
    by_octave(f, "left over", inner(s.left_over, s.frames), s.frames, s.one.level);
    if (s.silent.size() > (size_t)(2 * r)) {
        bursts(f, "the quiet stretch, against the 1 kHz tone", inner(s.silent, r), r);
        by_octave(f, "the quiet stretch", inner(s.silence, s.frames), s.frames, s.one.level);
    }
    return found;
}

// ---- finding the takes

struct Span { size_t from, to; };

std::vector<Span> takes(const Sound& sound) {
    double rate = sound.rate;
    size_t block = (size_t)(rate / 100.0), blocks = sound.side[0].size() / block;
    std::vector<double> high(blocks);
    double w = 2 * PI * TONE1 / rate;
    for (size_t k = 0; k < blocks; ++k) {
        double re = 0.0, im = 0.0;
        for (size_t i = 0; i < block; ++i) {
            double x = sound.side[0][k * block + i] + (sound.two ? sound.side[1][k * block + i] : 0.0);
            re += x * std::cos(w * (double)i); im += x * std::sin(w * (double)i);
        }
        high[k] = std::sqrt(re * re + im * im) / (double)block;
    }
    double limit = 0.25 * percentile(high, 0.8);
    std::vector<Span> out;
    for (size_t k = 0; k < blocks;) {
        if (high[k] <= limit) { ++k; continue; }
        size_t end = k, quiet = 0;
        for (size_t j = k; j < blocks && quiet < 600; ++j) { if (high[j] > limit) { end = j; quiet = 0; } else ++quiet; }   // a hole under six seconds is a drop
        if (end - k > 2000) out.push_back(Span{ k * block, (end + 1) * block });
        k = end + 1;
    }
    return out;
}

std::vector<double> piece(const std::vector<float>& v, size_t from, size_t to) {
    if (to > v.size()) to = v.size();
    if (from > to) from = to;
    return std::vector<double>(v.begin() + (long)from, v.begin() + (long)to);
}

int read(const char* in, const std::string& dir) {
    Sound sound;
    std::string why;
    if (!read_wav(in, &sound, &why)) { std::fprintf(stderr, "%s: %s\n", in, why.c_str()); return 1; }
    double rate = sound.rate;
    bool two = sound.two;
    if (two) {                                              // two channels that carry the same are one
        double differ = 0.0, all = 0.0;
        for (size_t i = 0; i < sound.side[0].size(); i += 7) { double d = sound.side[0][i] - sound.side[1][i]; differ += d * d; all += sound.side[0][i] * sound.side[0][i]; }
        if (all > 0.0 && differ / all < 1e-8) two = false;
    }
    std::vector<Span> found = takes(sound);
    std::string path = dir + "/report.txt";
    FILE* f = std::fopen(path.c_str(), "w");
    if (!f) { std::fprintf(stderr, "cannot write %s\n", path.c_str()); return 1; }
    std::fprintf(f, "%s: %.1f s at %u Hz, %s; takes found: %zu%s\n", in, (double)sound.side[0].size() / rate, sound.rate,
                 sound.two ? (two ? "two channels" : "two channels that carry the same") : "one channel", found.size(), found.size() == TAKES ? "" : "  (thirteen were expected: the names below are only numbers)");
    std::printf("takes found: %zu\n", found.size());
    for (size_t k = 0; k < found.size(); ++k) {
        size_t from = found[k].from, end = found[k].to;
        double lasted = (double)(end - from) / rate;
        size_t to = std::fabs(lasted - SOUNDING) < 1.5 ? from + (size_t)(SOUNDING * rate) : end;      // a drop at the very end must not shorten it
        size_t quiet_from = to + (size_t)(0.3 * rate), quiet_to = to + (size_t)((QUIET - 0.3) * rate);
        if (k + 1 < found.size() && quiet_to > found[k + 1].from) quiet_to = found[k + 1].from;
        std::fprintf(f, "\n== take %zu: %s == from %.1f s, %.1f s long\n", k + 1, found.size() == TAKES ? TAKE[k] : "?", (double)from / rate, lasted);
        Side side[2];
        Found got[2];
        for (int c = 0; c < (two ? 2 : 1); ++c) {
            side[c] = measure(piece(sound.side[c], from, to), piece(sound.side[c], quiet_from, quiet_to), rate);
            got[c] = describe(f, side[c], two ? (c ? "right" : "left") : "the one channel");
        }
        if (two) {
            const Side& l = side[0]; const Side& r = side[1];
            size_t under = 0, both = 0;
            for (size_t i = 0; i < l.one.loud.size() && i < r.one.loud.size(); ++i) if (l.one.loud[i] < 0.708) { ++under; if (r.one.loud[i] < 0.708) ++both; }
            std::fprintf(f, "  left with right: pitch goes together %.3f, loudness %.3f, left over %.3f; of the left's time in a drop the right is in one for %.0f %%\n",
                         together(l.one.pitch, r.one.pitch), together(l.one.loud, r.one.loud), together(l.rest, r.rest), under ? 100.0 * (double)both / (double)under : 0.0);
        }
        char name[64];
        std::snprintf(name, sizeof name, "/take-%02zu.csv", k + 1);
        FILE* c = std::fopen((dir + name).c_str(), "w");
        if (c) {
            std::fprintf(c, "seconds,pitch1,loud1,pitch2,loud2,rest%s\n", two ? ",pitch1r,loud1r,restr" : "");
            for (size_t i = 0; i < side[0].one.pitch.size(); ++i) {
                std::fprintf(c, "%.4f,%.5f,%.5f,%.5f,%.5f,%.2f", (double)i / side[0].rate, side[0].one.pitch[i], side[0].one.loud[i], side[0].two.pitch[i], side[0].two.loud[i], db(side[0].rest[i]));
                if (two && i < side[1].one.pitch.size()) std::fprintf(c, ",%.5f,%.5f,%.2f", side[1].one.pitch[i], side[1].one.loud[i], db(side[1].rest[i]));
                std::fprintf(c, "\n");
            }
            std::fclose(c);
        }
        std::printf("take %zu (%s): pitch rms %.3f %%, drops %zu, snags %zu\n", k + 1, found.size() == TAKES ? TAKE[k] : "?", rms(inner(side[0].one.pitch, side[0].rate)), got[0].drops, got[0].snags);
    }
    std::fclose(f);
    std::printf("report: %s\n", path.c_str());
    return 0;
}

// ---- checking the measuring itself

int self() {
    const double rate = 48000.0, seconds = 30.0;
    size_t n = (size_t)(rate * seconds);
    std::vector<double> x(n);
    unsigned seed = 7;
    double ph1 = 0.0, ph2 = 0.0;
    for (size_t i = 0; i < n; ++i) {
        double t = (double)i / rate;
        double off = 0.01 * std::sin(2 * PI * 1.3 * t) + 0.002 * std::sin(2 * PI * 12.0 * t);      // wow of 1 %, flutter of 0.2 %
        if (t >= 20.0 && t < 20.03) off += 0.05;                                                 // a snag: 5 % up for 30 ms
        double gain = 1.0 + 0.1 * std::sin(2 * PI * 9.0 * t);                                    // the loudness shakes by a tenth
        if (t >= 10.0 && t < 10.08) gain *= 0.1;                                                 // a drop: 20 dB down for 80 ms
        ph1 += 2 * PI * TONE1 * (1.0 + off) / rate; ph2 += 2 * PI * TONE2 * (1.0 + off) / rate;
        seed = seed * 1664525u + 1013904223u;
        double hiss = ((double)(seed >> 8) / 8388608.0 - 1.0) * (t >= 25.0 && t < 25.05 ? 0.02 : 0.0002);   // a burst at 25 s
        x[i] = gain * (LEVEL1 * std::sin(ph1) + LEVEL2 * std::sin(ph2)) + hiss;
    }
    Side s = measure(x, std::vector<double>(), rate);
    Found got = describe(stdout, s, "made signal: wow 1 % at 1.3 Hz, flutter 0.2 % at 12 Hz, loudness +-10 % at 9 Hz, a drop of 20 dB for 80 ms at 10 s, a snag of 5 % for 30 ms at 20 s, a burst at 25 s");
    std::vector<double> pitch = inner(s.one.pitch, s.rate);
    Spectrum spectrum = welch(pitch, s.rate, 16384);
    int failed = 0;
    auto check = [&](const char* what, double is, double from, double to) {
        bool good = is >= from && is <= to;
        std::printf("%s %s: %.4f (wanted %.4f to %.4f)\n", good ? "holds" : "FAILS", what, is, from, to);
        if (!good) ++failed;
    };
    check("wow, rms %", band(spectrum, 1.0, 1.7), 0.68, 0.73);
    check("flutter, rms %", band(spectrum, 11.0, 13.0), 0.130, 0.160);     // the snag adds a little everywhere
    check("where the wow is, Hz", strongest(spectrum, 0.1, 4.0), 1.2, 1.4);
    check("where the flutter is, Hz", strongest(spectrum, 4.0, 250.0), 11.5, 12.5);
    check("level of the tone, dB", db(s.one.level), db(LEVEL1) - 0.2, db(LEVEL1) + 0.2);
    check("second tone under the first, dB", db(s.one.level / s.two.level), 5.8, 6.2);
    check("drops", (double)got.drops, 1, 1);
    check("deepest drop, dB", got.deepest, -21.5, -18.0);
    check("snags", (double)got.snags, 1, 1);
    check("highest snag, %", got.highest, 4.0, 5.6);
    check("left over, usual, dB", db(percentile(inner(s.rest, s.rate), 0.5)), -62.0, -52.0);
    std::printf("%d failed\n", failed);
    return failed ? 1 : 0;
}

}  // namespace

#ifndef TAPEMETER_AS_PART                                  // modelmeter.cpp takes this file's tools and has its own main
int main(int argc, char** argv) {
    if (argc == 3 && std::strcmp(argv[1], "probe") == 0) {
        std::vector<double> out = probe(44100.0);
        if (!write_wav16(argv[2], out, 44100)) { std::fprintf(stderr, "cannot write %s\n", argv[2]); return 1; }
        std::printf("%s: %.0f s, %d takes\n", argv[2], (double)out.size() / 44100.0, (int)TAKES);
        return 0;
    }
    if (argc == 4 && std::strcmp(argv[1], "read") == 0) return read(argv[2], argv[3]);
    if (argc == 2 && std::strcmp(argv[1], "self") == 0) return self();
    std::fprintf(stderr, "tapemeter probe out.wav | read in.wav outdir | self\n");
    return 2;
}
#endif
