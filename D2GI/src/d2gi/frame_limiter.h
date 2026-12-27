#ifndef D2GI_D2GI_FRAME_LIMITER_H_
#define D2GI_D2GI_FRAME_LIMITER_H_

#include <chrono>

namespace d2gi {

class FrameLimiter {
  public:
    using time_point = std::chrono::steady_clock::time_point;
    using nanoseconds = std::chrono::nanoseconds;

    ~FrameLimiter();

    void SetLimit(unsigned int limit);
    void Limit();
  private:
    void RequestSchedulerPrecision();
    void ReleaseSchedulerPrecision();
    bool IsEnabled() { return frame_limit_ > 0; }

    unsigned int frame_limit_ = 0;

    nanoseconds frame_time_;
    nanoseconds frame_sleep_time_;

    time_point last_frame_time_;
};

}

#endif
