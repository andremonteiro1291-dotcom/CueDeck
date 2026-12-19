#include "failover/FailoverClock.h"

#include <chrono>
#include <cmath>

namespace cuedeck::failover
{
namespace
{
FailoverTimeUs steadyNowUs()
{
  using clock = std::chrono::steady_clock;
  return (FailoverTimeUs) std::chrono::duration_cast<std::chrono::microseconds>(
             clock::now().time_since_epoch())
      .count();
}
}

FailoverClock::FailoverClock(NowFn nowFn)
  : nowFn_(std::move(nowFn))
{
  if (! nowFn_)
    nowFn_ = steadyNowUs;
}

void FailoverClock::setNowFn(NowFn nowFn)
{
  nowFn_ = std::move(nowFn);
  if (! nowFn_)
    nowFn_ = steadyNowUs;
}

FailoverTimeUs FailoverClock::nowUs() const
{
  return nowFn_ ? nowFn_() : steadyNowUs();
}

ClockEstimate FailoverClock::estimate(const ClockSample& s) noexcept
{
  ClockEstimate e;
  if (s.t4 < s.t1 || s.t3 < s.t2)
    return e;

  const double t1 = (double) s.t1;
  const double t2 = (double) s.t2;
  const double t3 = (double) s.t3;
  const double t4 = (double) s.t4;

  e.rttUs = (t4 - t1) - (t3 - t2);
  if (e.rttUs < 0.0)
    return e;

  e.offsetUs = ((t2 - t1) + (t3 - t4)) * 0.5;
  e.valid = true;
  return e;
}

bool FailoverClock::acceptSample(const ClockSample& s, double maxRttUs)
{
  const auto e = estimate(s);
  if (! e.valid || e.rttUs > maxRttUs)
    return false;
  estimate_ = e;
  return true;
}

FailoverTimeUs FailoverClock::toPeerA(FailoverTimeUs localB) const noexcept
{
  if (! estimate_.valid)
    return localB;
  // localB ≈ peerA + offset  ⇒  peerA ≈ localB − offset
  return (FailoverTimeUs) std::llround((double) localB - estimate_.offsetUs);
}
}
