#pragma once

#include <cstdint>
#include <functional>

namespace cuedeck::failover
{
/** Instantes monotónicos em microssegundos (injectáveis para testes). */
using FailoverTimeUs = std::int64_t;

struct ClockSample
{
  FailoverTimeUs t1 = 0; // A envia
  FailoverTimeUs t2 = 0; // B recebe
  FailoverTimeUs t3 = 0; // B responde
  FailoverTimeUs t4 = 0; // A recebe
};

struct ClockEstimate
{
  /** Offset B−A em microssegundos: ((t2−t1)+(t3−t4))/2 */
  double offsetUs = 0.0;
  /** RTT = (t4−t1)−(t3−t2) */
  double rttUs = 0.0;
  bool valid = false;
};

/**
 * Relógio de failover com fonte injectável.
 * Nunca comparar epochs locais de calendário directamente entre PCs.
 */
class FailoverClock
{
public:
  using NowFn = std::function<FailoverTimeUs()>;

  explicit FailoverClock(NowFn nowFn = {});

  void setNowFn(NowFn nowFn);
  FailoverTimeUs nowUs() const;

  static ClockEstimate estimate(const ClockSample& s) noexcept;

  /** Actualiza estimativa se a amostra for válida e o RTT não for outlier grosseiro. */
  bool acceptSample(const ClockSample& s, double maxRttUs = 500'000.0);

  bool hasEstimate() const noexcept { return estimate_.valid; }
  ClockEstimate lastEstimate() const noexcept { return estimate_; }

  /** Converte instante local B para referencial A (se houver estimativa). */
  FailoverTimeUs toPeerA(FailoverTimeUs localB) const noexcept;

private:
  NowFn nowFn_;
  ClockEstimate estimate_;
};
}
