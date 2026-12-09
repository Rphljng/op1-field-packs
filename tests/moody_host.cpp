// moody on a computer: the pack's own sound code (moody/moody_core.h) run over a WAV file, block by block as the unit
// runs it, so that the looper can be heard before anything goes onto a unit.
//
//   moody_host in.wav out.wav [event ...]
//
// An event is a time in milliseconds and what happens then:
//   2000:down     the knob goes down          2000:up      the knob comes up
//   2000:tap      down, and up 60 ms later
//   0:clock=8     the clock, 0 to 10 (2000, 3000, 4000, 6000, 8000, 12000, 16000, 24000, 32000, 48000, 64000 Hz)
//   0:length=100  the length, 0 to 100        0:speed=5    the speed, 0 to 7 (back 4, 2, 1, a half; on a half, 1, 2, 4)
//   0:mix=50      the mix, 0 to 100           0:on=1       switched on (1, as at the start) or off (0)
//   0:stretch=1   stretched (1) or the tape (0)   0:way=2   the way: 0 the tape, 1 stretched, 2 in bursts
//   0:grain=50    a grain's size, 0 to 100       0:amount=100   the stretch's amount: 50 the head stands, 100 on at
//                 the clock's speed, 0 backward at it
//   0:pace=50     in bursts, how long a step lasts, 0 to 100: an eighth of the loop's time at 50, four times as
//                 fast at 100, four times as slow at 0
//   0:sense=0     in bursts, how little of what comes in stirs the pattern, 0 to 100: never at 0
//   0:place=0     where the part that is played lies in the whole loop, 0 to 100
//   0:way=3       masked: the tape, broken by what comes in over the sense's edge; 0:depth=76 the variance, 0 to 100: crushed under 50, bent over it
//   0:bpm=0       in time with a tempo (0: free); then 0:division=11 the loop's length (0 to 14: a 32nd of a bar, a 24th, 16th, 12th,
//                 8th, 6th, quarter, third, half, two thirds, three quarters, 1, 2, 4, 8 bars), 0:note=3 a burst's step (0 to 7: a
//                 half of a bar down to a 32nd), 0:gnote=4 the time from grain to grain (0 to 7: a 32nd of a bar up to a half)
//   0:dirt=0      how hard the loop as heard is driven, 0 to 100      0:smear=0   how much it is smeared out, 0 to 100
// At the start: on, clock 8, length 100, speed 5, mix 50, the tape, grain 50, amount 100,
// a pace of 50, sense 0, place 0, a depth of 76, no dirt, no smear.
//
// Reads PCM of 16 bits, one or two channels, at 44.1 kHz (what tests/moody_listen.py writes); writes 24 bits, two
// channels.

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../moody/moody_core.h"

namespace {

struct Event { size_t frame; std::string name; int value; };

unsigned word_at(const std::vector<unsigned char>& b, size_t at, unsigned bytes) {
    unsigned v = 0;
    for (unsigned i = 0; i < bytes; ++i) v |= (unsigned)b[at + i] << (8 * i);
    return v;
}

bool read_wav(const char* path, std::vector<int>* left, std::vector<int>* right, std::string* why) {
    FILE* f = std::fopen(path, "rb");
    if (!f) { *why = "cannot open it"; return false; }
    std::vector<unsigned char> b;
    unsigned char chunk[65536];
    size_t got;
    while ((got = std::fread(chunk, 1, sizeof chunk, f)) > 0) b.insert(b.end(), chunk, chunk + got);
    std::fclose(f);
    if (b.size() < 12 || std::memcmp(&b[0], "RIFF", 4) != 0 || std::memcmp(&b[8], "WAVE", 4) != 0) { *why = "not a WAV file"; return false; }
    unsigned format = 0, channels = 0, bits = 0, rate = 0;
    size_t data_at = 0, data_bytes = 0;
    for (size_t at = 12; at + 8 <= b.size();) {
        size_t bytes = word_at(b, at + 4, 4);
        if (bytes > b.size() - at - 8) bytes = b.size() - at - 8;
        if (std::memcmp(&b[at], "fmt ", 4) == 0 && bytes >= 16) {
            format = word_at(b, at + 8, 2);
            channels = word_at(b, at + 10, 2);
            rate = word_at(b, at + 12, 4);
            bits = word_at(b, at + 22, 2);
        } else if (std::memcmp(&b[at], "data", 4) == 0) {
            data_at = at + 8;
            data_bytes = bytes;
        }
        at += 8 + bytes + (bytes & 1);
    }
    if (format != 1 || bits != 16 || (channels != 1 && channels != 2) || rate != 44100 || data_at == 0) {
        *why = "not PCM of 16 bits, one or two channels, at 44.1 kHz";
        return false;
    }
    size_t frames = data_bytes / (2 * channels);
    left->resize(frames);
    right->resize(frames);
    for (size_t i = 0; i < frames; ++i) {
        size_t at = data_at + i * 2 * channels;
        int l = (short)word_at(b, at, 2), r = channels == 2 ? (short)word_at(b, at + 2, 2) : l;
        (*left)[i] = l * 65536;
        (*right)[i] = r * 65536;
    }
    return true;
}

void put(std::vector<unsigned char>* out, unsigned v, unsigned bytes) {
    for (unsigned i = 0; i < bytes; ++i) out->push_back((unsigned char)(v >> (8 * i)));
}

bool write_wav(const char* path, const std::vector<int>& left, const std::vector<int>& right) {
    std::vector<unsigned char> out;
    unsigned data = (unsigned)left.size() * 6;
    out.insert(out.end(), { 'R', 'I', 'F', 'F' });
    put(&out, 36 + data, 4);
    out.insert(out.end(), { 'W', 'A', 'V', 'E', 'f', 'm', 't', ' ' });
    put(&out, 16, 4); put(&out, 1, 2); put(&out, 2, 2); put(&out, 44100, 4); put(&out, 44100 * 6, 4); put(&out, 6, 2); put(&out, 24, 2);
    out.insert(out.end(), { 'd', 'a', 't', 'a' });
    put(&out, data, 4);
    for (size_t i = 0; i < left.size(); ++i) { put(&out, (unsigned)(left[i] >> 8), 3); put(&out, (unsigned)(right[i] >> 8), 3); }
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    bool ok = std::fwrite(&out[0], 1, out.size(), f) == out.size();
    return std::fclose(f) == 0 && ok;
}

int usage() {
    std::fprintf(stderr, "moody_host in.wav out.wav [event ...]\n  an event: ms:down, ms:up, ms:tap, ms:clock=0..10, ms:length=0..100, ms:speed=0..7, ms:mix=0..100, ms:on=0|1, ms:stretch=0|1, ms:way=0..2, ms:grain=0..100, ms:amount=0..100, ms:pace=0..100, ms:sense=0..100, ms:place=0..100\n");
    return 2;
}

}   // namespace

int main(int argc, char** argv) {
    if (argc < 3) return usage();
    std::vector<int> left, right;
    std::string why;
    if (!read_wav(argv[1], &left, &right, &why)) { std::fprintf(stderr, "%s: %s\n", argv[1], why.c_str()); return 1; }
    std::vector<Event> events;
    for (int i = 3; i < argc; ++i) {
        const char* colon = std::strchr(argv[i], ':');
        if (!colon) return usage();
        size_t frame = (size_t)std::atoi(argv[i]) * 441 / 10;
        std::string what = colon + 1;
        size_t equals = what.find('=');
        Event e = { frame, what.substr(0, equals), equals == std::string::npos ? 0 : std::atoi(what.c_str() + equals + 1) };
        if (e.name == "tap") {
            events.push_back(Event{ frame, "down", 0 });
            events.push_back(Event{ frame + 2646, "up", 0 });
        } else if (e.name == "down" || e.name == "up" || e.name == "clock" || e.name == "length" || e.name == "speed" || e.name == "mix" || e.name == "on" || e.name == "stretch" || e.name == "grain" || e.name == "amount" || e.name == "way" || e.name == "pace" || e.name == "sense" || e.name == "place" || e.name == "bpm" || e.name == "division" || e.name == "note" || e.name == "gnote" || e.name == "depth" || e.name == "dirt" || e.name == "smear") {
            events.push_back(e);
        } else {
            return usage();
        }
    }
    std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return a.frame < b.frame; });
    size_t frames = left.size();
    frames += (64 - frames % 64) % 64;
    left.resize(frames, 0);
    right.resize(frames, 0);
    Moody moody = Moody();
    std::vector<int> ring(MOODY_BYTES / 4, 0);         // all zero, as the base hands the memory over
    MoodyKnobs knobs = MoodyKnobs();
    knobs.on = 1;
    knobs.clock = MOODY_CLOCK_FIRST;
    knobs.length = MOODY_LENGTH_FIRST;
    knobs.speed = MOODY_SPEED_FIRST;
    knobs.mix = MOODY_MIX_FIRST;
    knobs.grain = MOODY_GRAIN_FIRST;
    knobs.amount = MOODY_AMOUNT_FIRST;
    knobs.pace = MOODY_PACE_FIRST;
    knobs.sense = MOODY_SENSE_FIRST;
    knobs.depth = MOODY_DEPTH_FIRST;
    knobs.division = MOODY_DIVISION_FIRST;
    knobs.step_note = MOODY_STEP_NOTE_FIRST;
    knobs.grain_note = MOODY_GRAIN_NOTE_FIRST;
    size_t next = 0;
    for (size_t at = 0; at < frames; at += 64) {
        for (; next < events.size() && events[next].frame < at + 64; ++next) {
            const Event& e = events[next];
            if (e.name == "down") { knobs.down = 1; ++knobs.presses; }
            else if (e.name == "up") knobs.down = 0;
            else if (e.name == "clock") knobs.clock = e.value;
            else if (e.name == "length") knobs.length = e.value;
            else if (e.name == "speed") knobs.speed = e.value;
            else if (e.name == "mix") knobs.mix = e.value;
            else if (e.name == "stretch") knobs.way = e.value ? MOODY_STRETCH : MOODY_TAPE;
            else if (e.name == "way") knobs.way = e.value;
            else if (e.name == "pace") knobs.pace = e.value;
            else if (e.name == "place") knobs.place = e.value;
            else if (e.name == "sense") knobs.sense = e.value;
            else if (e.name == "grain") knobs.grain = e.value;
            else if (e.name == "amount") knobs.amount = e.value - MOODY_AMOUNT_MOST;
            else if (e.name == "depth") knobs.depth = e.value;
            else if (e.name == "bpm") knobs.period = e.value ? (u32)(44100.0 * 60.0 / e.value / 96.0 * 262144.0 + 0.5) : 0u;
            else if (e.name == "division") knobs.division = e.value;
            else if (e.name == "note") knobs.step_note = e.value;
            else if (e.name == "gnote") knobs.grain_note = e.value;
            else if (e.name == "dirt") knobs.dirt = e.value;
            else if (e.name == "smear") knobs.smear = e.value;
            else knobs.on = e.value;
        }
        moody_block(&moody, &ring[0], &knobs, &left[at], &right[at], 64);
    }
    if (!write_wav(argv[2], left, right)) { std::fprintf(stderr, "cannot write %s\n", argv[2]); return 1; }
    return 0;
}
