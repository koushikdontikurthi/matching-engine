#include <array>
#include <iostream>
#include <cstdint>
#include <cmath>

struct Histogram {
    static constexpr std::size_t SIZE = 10'000;

    std::array<uint64_t, SIZE> counts{};
    uint64_t total = 0;
    int64_t max_seen = 0;

    void record(int64_t ns) {
        if (ns > max_seen) {
            max_seen = ns;
        }
        if (ns < 0) {
            ns = 0;
        }
        if (ns >= static_cast<int64_t>(SIZE)) {
            ns = SIZE - 1;
        }
        counts[ns]++;
        total++;
    }

    // FIX 1: percentile is now INSIDE the struct (the }; moved below it)
    int64_t percentile(double p) const {
        if (total == 0) {
            return 0;
        }
        if (p >= 1.0) {
            return max_seen;
        }
        uint64_t target_count = static_cast<uint64_t>(std::ceil(p * total));
        if (target_count == 0) {
            target_count = 1;
        }
        uint64_t running = 0;
        for (std::size_t i = 0; i < SIZE; i++) {
            running += counts[i];
            if (running >= target_count) {   // FIX 2: same name everywhere
                return static_cast<int64_t>(i);
            }
        }
        return max_seen;                     // FIX 3: never fall off the end
    }
};  // ← struct ends HERE now

int main() {
    Histogram hist;

    // the 10 samples from the exam example
    int64_t samples[] = {15, 14, 15, 22, 15, 14, 16, 15, 16, 98};
    for (int64_t s : samples) {
        hist.record(s);
    }

    std::cout << "Total: " << hist.total << "\n";
    std::cout << "p50:  " << hist.percentile(0.50) << "  (expect 15)\n";
    std::cout << "p90:  " << hist.percentile(0.90) << "  (expect 22)\n";
    std::cout << "p100: " << hist.percentile(1.00) << "  (expect 98)\n";
    return 0;
}