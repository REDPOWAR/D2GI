
#include "d2gi/frame_limiter.h"

#include <windows.h>

#include <chrono>
#include <thread>

namespace d2gi {

using namespace std::chrono_literals;
using std::chrono::steady_clock;
using std::chrono::nanoseconds;
using std::chrono::milliseconds;
using std::chrono::duration_cast;
using std::this_thread::sleep_until;
using std::this_thread::yield;

static constexpr unsigned int SchedulerPeriodMilliseconds = 1;

FrameLimiter::~FrameLimiter() {
    if (IsEnabled())
        ReleaseSchedulerPrecision();
}

void FrameLimiter::SetLimit(unsigned int limit) {
    if (limit == frame_limit_)
        return;

    auto was_enabled = IsEnabled();
    frame_limit_ = limit;

    if (was_enabled && !IsEnabled()) {
        ReleaseSchedulerPrecision();
    } else if (!was_enabled && IsEnabled()) {
        RequestSchedulerPrecision();
    }

    if (!IsEnabled())
        return;

    frame_time_ = duration_cast<nanoseconds>(1s) / frame_limit_;

    auto max_extra_sleep_time = 2 * milliseconds(SchedulerPeriodMilliseconds);
    frame_sleep_time_ = frame_time_ > max_extra_sleep_time ? frame_time_ - max_extra_sleep_time : nanoseconds::zero();
}

void FrameLimiter::Limit() {
    if (!IsEnabled())
        return;

    auto current_frame_sleep_end_time = last_frame_time_ + frame_sleep_time_;
    if (steady_clock::now() < current_frame_sleep_end_time)
        sleep_until(current_frame_sleep_end_time);

    auto current_frame_end_time = last_frame_time_ + frame_time_;
    while (steady_clock::now() < current_frame_end_time)
        yield();

    last_frame_time_ = steady_clock::now();
}

void FrameLimiter::RequestSchedulerPrecision() {
    timeBeginPeriod(SchedulerPeriodMilliseconds);
}

void FrameLimiter::ReleaseSchedulerPrecision() {
    timeEndPeriod(SchedulerPeriodMilliseconds);
}

}
