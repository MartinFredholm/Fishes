#include "doctest/doctest.h"

#include "frame_pacer.h"
#include <cmath>
#include <vector>

namespace {

constexpr double TIMER_TICK = 0.001; // [s]
constexpr double RUN_TIME = 10.0;    // [s]
constexpr double FRAME_RATES[] = {60.0, 100.0, 120.0, 144.0}; // [Hz]
constexpr int FRAMES_LOST_TO_TICK_ROUNDING = 2;

std::vector<double> frameTimesUnderTimer(double frame_rate, double run_time,
                                         double tick_interval,
                                         double work_time) {
    FramePacer pacer = startPacing(frame_rate, 0.0);
    std::vector<double> times;
    double now = 0.0;
    while (now < run_time) {
        if (takeFrameIfDue(pacer, now)) {
            times.push_back(now);
            now += work_time;
        }
        now += tick_interval;
    }
    return times;
}

int mostFramesInAnyWindow(const std::vector<double> &times, double window) {
    int most = 0;
    for (size_t first = 0; first < times.size(); ++first) {
        size_t last = first;
        while (last < times.size() && times[last] < times[first] + window)
            ++last;
        most = std::max(most, int(last - first));
    }
    return most;
}

} // namespace

TEST_CASE("the first frame is due at once") {
    FramePacer pacer = startPacing(FRAME_RATES[0], 3.0);
    CHECK(takeFrameIfDue(pacer, 3.0));
}

TEST_CASE("the next frame is due when its period has passed, not before") {
    for (double rate : FRAME_RATES) {
        double period = 1.0 / rate;
        FramePacer pacer = startPacing(rate, 0.0);
        REQUIRE(takeFrameIfDue(pacer, 0.0));
        CHECK_FALSE(takeFrameIfDue(pacer, 0.5 * period));
        CHECK_FALSE(takeFrameIfDue(pacer, 0.99 * period));
        CHECK(takeFrameIfDue(pacer, period));
    }
}

TEST_CASE("with a fast timer and quick frames the frame rate is the target "
          "rate") {
    for (double rate : FRAME_RATES) {
        std::vector<double> times =
            frameTimesUnderTimer(rate, RUN_TIME, TIMER_TICK, 0.0);
        CHECK(std::abs(double(times.size()) - rate * RUN_TIME) <=
              FRAMES_LOST_TO_TICK_ROUNDING);
    }
}

TEST_CASE("frames slower than the period are drawn on the next tick") {
    for (double rate : FRAME_RATES) {
        double work_time = 1.5 / rate;
        std::vector<double> times =
            frameTimesUnderTimer(rate, RUN_TIME, TIMER_TICK, work_time);
        for (size_t i = 1; i < times.size(); ++i)
            CHECK(times[i] - times[i - 1] ==
                  doctest::Approx(work_time + TIMER_TICK));
    }
}

TEST_CASE("after a stall the pacer does not catch up with a burst") {
    for (double rate : FRAME_RATES) {
        double period = 1.0 / rate;
        FramePacer pacer = startPacing(rate, 0.0);
        REQUIRE(takeFrameIfDue(pacer, 0.0));
        double after_stall = 20.0 * period;
        REQUIRE(takeFrameIfDue(pacer, after_stall));
        CHECK_FALSE(takeFrameIfDue(pacer, after_stall + TIMER_TICK));
        CHECK(takeFrameIfDue(pacer, after_stall + period));
    }
}

TEST_CASE("no window of time holds more frames than the target rate allows") {
    constexpr double WINDOW = 1.0; // [s]
    constexpr int FRAMES_ALLOWED_BY_WINDOW_EDGES = 2;
    for (double rate : FRAME_RATES) {
        for (double tick : {TIMER_TICK, 0.3 / rate, 0.7 / rate}) {
            for (double work : {0.0, 0.2 / rate, 0.9 / rate}) {
                std::vector<double> times =
                    frameTimesUnderTimer(rate, RUN_TIME, tick, work);
                CHECK(mostFramesInAnyWindow(times, WINDOW) <=
                      rate * WINDOW + FRAMES_ALLOWED_BY_WINDOW_EDGES);
            }
        }
    }
}
