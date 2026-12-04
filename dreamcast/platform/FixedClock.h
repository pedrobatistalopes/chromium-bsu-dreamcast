#pragma once
#include <cstdint>
namespace dc {
// Absolute deadlines: preserve 50 simulation calls/s independently of swap waits.
struct FixedClock {
    static constexpr uint64_t step=20000;
    static constexpr uint64_t maxDebt=100000; // at most five 20 ms steps behind presentation
    uint64_t deadline;
    explicit FixedClock(uint64_t now):deadline(now){}
    bool due(uint64_t now) const {return now>=deadline;}
    void consumed(){deadline+=step;}
    // Bound catch-up debt when rendering cannot sustain 50 presentations/s.
    // Returns overdue logical deadlines skipped; each actual update remains 20 ms.
    uint64_t limitDebt(uint64_t now) {
        if(now<=deadline || now-deadline<=maxDebt) return 0;
        uint64_t skipped=(now-deadline-maxDebt)/step;
        deadline+=skipped*step;
        return skipped;
    }
};
}
