// moody makes most blocks pass by pass and all others frame by frame (moody/moody_core.h): both must sound the same,
// to the bit. This holds the two against each other on a computer, over random sounds, knobs and presses.
//
//   c++ -std=c++11 -O2 -Wall -Werror -o moody_same tests/moody_same.cpp && ./moody_same
//   ./moody_same 100 200    other random runs than the first 40
//
// First with the bursts' looking through the loop never resting, so that every block must be the same: the sound, the
// loop and where everything stands. Then with it resting as on the unit, against never: once the knobs have been left
// alone, the same sounds must have been found.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace slow {                                           // frame by frame, always looking
#define MOODY_QUICK 0
#define MOODY_SCAN_TIMES 0xffffffffu
#include "../moody/moody_core.h"
}
#undef MOODY_CORE_H
#undef MOODY_QUICK
namespace quick {                                          // pass by pass, always looking
#define MOODY_QUICK 1
#include "../moody/moody_core.h"
}
#undef MOODY_CORE_H
#undef MOODY_QUICK
#undef MOODY_SCAN_TIMES
namespace shipped {                                        // as in the pack
#include "../moody/moody_core.h"
}

namespace {

unsigned seed;
unsigned below(unsigned n) {
    seed = seed * 1664525u + 1013904223u;
    return (unsigned)(((unsigned long long)(seed ^ (seed >> 15)) * n) >> 32);
}

long blocks = 0, bursts = 0;

template <class Core, class Knobs> struct Side {
    Core core;
    Knobs knobs;
    std::vector<int> ring;
    int left[64], right[64];
    Side() : ring(slow::MOODY_BYTES / 4, 0) { std::memset(&core, 0, sizeof core); }
    void take(const slow::MoodyKnobs& k, const int* l, const int* r) {
        static_assert(sizeof(Knobs) == sizeof(k), "the same knobs");
        std::memcpy(&knobs, &k, sizeof k);
        std::memcpy(left, l, sizeof left);
        std::memcpy(right, r, sizeof right);
    }
};

// One random run; `settle` blocks at its end with the knobs left alone. Answers what differs, or 0.
template <class Core, class Knobs, class Block> const char* run(unsigned number, int settle, Block block) {
    seed = number * 7919u + 1u;
    Side<slow::Moody, slow::MoodyKnobs> a;
    Side<Core, Knobs> b;
    slow::MoodyKnobs k;
    std::memset(&k, 0, sizeof k);
    k.on = 1; k.apart = 1; k.length = 100; k.mix = 50;
    k.clock = (int)below(11); k.speed = (int)below(8); k.way = (int)below(4);
    if (settle) k.way = slow::MOODY_BURST;
    k.amount = (int)below(101) - 50; k.grain = (int)below(101); k.pace = (int)below(101); k.sense = (int)below(101);
    k.depth = (int)below(101); k.division = (int)below(15); k.step_note = (int)below(8); k.grain_note = (int)below(8);
    unsigned tone = 0, down = 0, loud = below(4);
    int turned = 1500 + (int)below(3000), first = 200 + (int)below(3) * 300;
    for (int t = 0; t < turned + settle; ++t) {
        if (t == first || (t < turned && !settle && below(900) == 0)) { ++k.presses; k.down = 1; down = below(3) ? 1 : below(400); }
        else if (down) { if (--down == 0) k.down = 0; }
        else k.down = 0;
        if (t < turned && below(150) == 0) switch (below(settle ? 11 : 16)) {
            case 0: k.clock = (int)below(11); break;
            case 1: k.length = below(2) ? 100 : (int)below(101); break;
            case 2: k.speed = (int)below(8); break;
            case 3: k.mix = (int)below(101); break;
            case 4: k.dirt = (int)(below(2) * below(101)); break;
            case 5: k.smear = (int)(below(2) * below(101)); break;
            case 6: k.grain = (int)below(101); break;
            case 7: k.amount = (int)below(101) - 50; break;
            case 8: k.pace = (int)below(101); break;
            case 9: k.sense = (int)below(101); break;
            case 10: k.place = (int)below(101); break;
            case 11: case 12: k.way = (int)below(4); break;
            case 13: k.depth = (int)below(101); break;
            case 14: k.period = below(2) ? 0u : (1u << 22) + below(1u << 28); break;
            case 15: k.on = below(6) ? 1 : 0; break;
        }
        int left[64], right[64], fall = (t % 170) * 190, level = 0x7fff - (fall > 0x7f00 ? 0x7f00 : fall);   // plucked notes, or noise
        for (int i = 0; i < 64; ++i) {
            tone += 21427000u + (unsigned)(t / 170) * 3000000u;
            int x = ((int)tone >> 16) * level;
            if (loud == 1) x >>= 6;
            if (loud == 3) x = (int)(below(65536) << 16);
            left[i] = x;
            right[i] = x - (x >> 2);
        }
        a.take(k, left, right);
        b.take(k, left, right);
        slow::moody_block(&a.core, &a.ring[0], &a.knobs, a.left, a.right, 64);
        block(&b.core, &b.ring[0], &b.knobs, b.left, b.right);
        ++blocks;
        if (settle) continue;
        if (std::memcmp(a.left, b.left, sizeof a.left) || std::memcmp(a.right, b.right, sizeof a.right)) return "the sound";
        if (std::memcmp(&a.core, &b.core, sizeof a.core)) return "where everything stands";
    }
    if (settle) {
        if (a.core.state != (unsigned)slow::MOODY_PLAYS) return 0;
        ++bursts;
        if (a.core.burst_count != b.core.burst_count || a.core.burst_peak != b.core.burst_peak) return "the bursts found";
        return std::memcmp(a.core.burst_at, b.core.burst_at, a.core.burst_count * sizeof a.core.burst_at[0]) ? "where the bursts are" : 0;
    }
    return std::memcmp(&a.ring[0], &b.ring[0], slow::MOODY_BYTES - 512) ? "the loop" : 0;   // the last 512 bytes are the passes' own work
}

void quick_block(quick::Moody* m, int* ring, const quick::MoodyKnobs* k, int* l, int* r) { quick::moody_block(m, ring, k, l, r, 64); }
void shipped_block(shipped::Moody* m, int* ring, const shipped::MoodyKnobs* k, int* l, int* r) { shipped::moody_block(m, ring, k, l, r, 64); }

}  // namespace

int main(int count, char** words) {
    unsigned from = count > 2 ? (unsigned)std::atoi(words[1]) : 0u, to = count > 2 ? (unsigned)std::atoi(words[2]) : 40u;
    int failed = 0;
    for (unsigned n = from; n < to; ++n) {
        const char* what = run<quick::Moody, quick::MoodyKnobs>(n, 0, quick_block);
        if (what) { ++failed; std::printf("FAILED: run %u: %s differs\n", n, what); }
    }
    for (unsigned n = from; n < from + (to - from + 3u) / 4u; ++n) {
        const char* what = run<shipped::Moody, shipped::MoodyKnobs>(n, 40000, shipped_block);
        if (what) { ++failed; std::printf("FAILED: resting, run %u: %s differ\n", n, what); }
    }
    std::printf("%ld blocks, %ld settled loops in bursts, %d failed\n", blocks, bursts, failed);
    return failed ? 1 : 0;
}
