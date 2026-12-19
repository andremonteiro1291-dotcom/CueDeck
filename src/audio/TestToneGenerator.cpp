#include "audio/TestToneGenerator.h"
#include "app/Localization.h"
#include "app/Utf8.h"

#include <juce_audio_formats/juce_audio_formats.h>

#if __has_include("TestTonesData.h")
 #include "TestTonesData.h"
 #define CUEDECK_HAS_TEST_TONES 1
#else
 #define CUEDECK_HAS_TEST_TONES 0
#endif

#include <cmath>

namespace cuedeck::audio
{
namespace
{
std::vector<float> loadMonoFromMemory(const void* data, size_t size, double& outSr)
{
  std::vector<float> out;
  outSr = 48000.0;
  if (data == nullptr || size == 0)
    return out;

  juce::AudioFormatManager formats;
  formats.registerBasicFormats();
  std::unique_ptr<juce::InputStream> stream(new juce::MemoryInputStream(data, size, false));
  std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(std::move(stream)));
  if (reader == nullptr || reader->lengthInSamples <= 0)
    return out;

  outSr = reader->sampleRate > 0.0 ? reader->sampleRate : 48000.0;
  const int n = (int) reader->lengthInSamples;
  juce::AudioBuffer<float> buf(juce::jmax(1, (int) reader->numChannels), n);
  if (! reader->read(&buf, 0, n, 0, true, true))
    return out;

  out.resize((size_t) n);
  for (int i = 0; i < n; ++i)
  {
    float s = buf.getSample(0, i);
    for (int ch = 1; ch < buf.getNumChannels(); ++ch)
      s += buf.getSample(ch, i);
    out[(size_t) i] = s / (float) juce::jmax(1, buf.getNumChannels());
  }
  return out;
}
}

void TestToneGenerator::prepare(double sampleRate, int /*maxBlock*/) noexcept
{
  sampleRate_ = juce::jmax(1.0, sampleRate);
  phase_ = 0.0;
  rampStep_ = (float) (1.0 / juce::jmax(1.0, sampleRate_ * 0.005));
  currentGainLin_ = enabled_.load(std::memory_order_relaxed) ? targetGainLin_ : 0.0f;
  for (auto& r : pinkRows_)
    r = 0;
  pinkRunning_ = 0;
  pinkIndex_ = 0;
}

void TestToneGenerator::loadSoundcheckAssets(const juce::String& languageCode)
{
  messageL_.clear();
  messageR_.clear();
  juce::ignoreUnused(languageCode); // Voz sempre en-US: left/right (sem tradução).
#if CUEDECK_HAS_TEST_TONES
  double srL = 48000.0, srR = 48000.0;
  messageL_ = loadMonoFromMemory(cuedeck_testtones::soundcheck_enUS_l_wav,
                                 (size_t) cuedeck_testtones::soundcheck_enUS_l_wavSize, srL);
  messageR_ = loadMonoFromMemory(cuedeck_testtones::soundcheck_enUS_r_wav,
                                 (size_t) cuedeck_testtones::soundcheck_enUS_r_wavSize, srR);
  messageSampleRate_ = srL > 0.0 ? srL : 48000.0;
#endif
}

void TestToneGenerator::resetSoundcheck() noexcept
{
  soundcheckPhase_ = SoundcheckPhase::VoiceL;
  voicePos_ = 0.0;
  pinkSamplesLeft_ = 0;
  phase_ = 0.0;
}

void TestToneGenerator::advanceSoundcheckPhase() noexcept
{
  switch (soundcheckPhase_)
  {
    case SoundcheckPhase::VoiceL:
      soundcheckPhase_ = SoundcheckPhase::PinkL;
      pinkSamplesLeft_ = (int) std::lround(kPinkSeconds * sampleRate_);
      break;
    case SoundcheckPhase::PinkL:
      soundcheckPhase_ = SoundcheckPhase::VoiceR;
      voicePos_ = 0.0;
      phase_ = 0.0;
      break;
    case SoundcheckPhase::VoiceR:
      soundcheckPhase_ = SoundcheckPhase::PinkR;
      pinkSamplesLeft_ = (int) std::lround(kPinkSeconds * sampleRate_);
      break;
    case SoundcheckPhase::PinkR:
      soundcheckPhase_ = SoundcheckPhase::VoiceL;
      voicePos_ = 0.0;
      phase_ = 0.0;
      break;
  }
}

void TestToneGenerator::setKind(TestToneKind kind) noexcept
{
  kind_ = kind;
  phase_ = 0.0;
  resetSoundcheck();
}

void TestToneGenerator::setEnabled(bool on) noexcept
{
  enabled_.store(on, std::memory_order_relaxed);
  if (on)
  {
    currentGainLin_ = 0.0f;
    phase_ = 0.0;
    resetSoundcheck();
  }
}

juce::String TestToneGenerator::statusLabel() const
{
  switch (kind_)
  {
    case TestToneKind::Sine:
      return cuedeck::u8s(u8"Seno ")
             + juce::String(frequencyHz_.load(std::memory_order_relaxed) / 1000.0, 3) + " kHz";
    case TestToneKind::Pink:
      return cuedeck::u8s(u8"Ruído rosa (loop)");
    case TestToneKind::White:
      return "White noise (loop)";
    case TestToneKind::Soundcheck:
      switch (soundcheckPhase_)
      {
        case SoundcheckPhase::VoiceL:
          return cuedeck::tr("testtone.soundcheck.phrase_l", u8"soundcheck QDeck left");
        case SoundcheckPhase::PinkL:
          return cuedeck::tr("testtone.soundcheck.phrase_l", u8"soundcheck QDeck left") + " (2s)";
        case SoundcheckPhase::VoiceR:
          return cuedeck::tr("testtone.soundcheck.phrase_r", u8"soundcheck QDeck right");
        case SoundcheckPhase::PinkR:
          return cuedeck::tr("testtone.soundcheck.phrase_r", u8"soundcheck QDeck right") + " (2s)";
      }
      break;
  }
  return {};
}

float TestToneGenerator::nextNoiseSample(bool pink) noexcept
{
  const std::uint32_t white = (std::uint32_t) juce::Random::getSystemRandom().nextInt();
  if (! pink)
  {
    const float s = ((float) ((int) (white & 0xffff)) / 32768.0f) - 1.0f;
    return s * currentGainLin_ * 0.2f;
  }

  pinkIndex_ = (pinkIndex_ + 1) & 15;
  pinkRunning_ -= pinkRows_[pinkIndex_];
  pinkRows_[pinkIndex_] = white;
  pinkRunning_ += white;
  return ((float) ((int) (pinkRunning_ >> 16)) / 32768.0f) * currentGainLin_ * 0.25f;
}

void TestToneGenerator::writeSample(juce::AudioBuffer<float>& buffer, int i, float s,
                                    TestToneChannelMask mask) noexcept
{
  const int chans = buffer.getNumChannels();
  for (int ch = 0; ch < chans; ++ch)
  {
    if (mask == TestToneChannelMask::Left && ch != 0)
      continue;
    if (mask == TestToneChannelMask::Right && ch != 1)
      continue;
    buffer.addSample(ch, i, s);
  }
}

void TestToneGenerator::process(juce::AudioBuffer<float>& buffer) noexcept
{
  const int n = buffer.getNumSamples();
  const int chans = buffer.getNumChannels();
  if (n <= 0 || chans <= 0)
    return;

  const bool wantOn = enabled_.load(std::memory_order_relaxed);
  const float target = wantOn ? targetGainLin_ : 0.0f;

  auto ramp = [&]()
  {
    if (currentGainLin_ < target)
      currentGainLin_ = juce::jmin(target, currentGainLin_ + rampStep_ * targetGainLin_);
    else if (currentGainLin_ > target)
      currentGainLin_ = juce::jmax(target, currentGainLin_ - rampStep_ * juce::jmax(targetGainLin_, 0.01f));
  };

  if (kind_ == TestToneKind::Soundcheck)
  {
    for (int i = 0; i < n; ++i)
    {
      ramp();
      if (! wantOn && currentGainLin_ <= 0.0001f)
        continue;

      for (int guard = 0; guard < 8; ++guard)
      {
        const bool leftSide = soundcheckPhase_ == SoundcheckPhase::VoiceL
                              || soundcheckPhase_ == SoundcheckPhase::PinkL;
        const int targetCh = leftSide ? 0 : 1;
        const bool isVoice = soundcheckPhase_ == SoundcheckPhase::VoiceL
                             || soundcheckPhase_ == SoundcheckPhase::VoiceR;
        const auto& msg = leftSide ? messageL_ : messageR_;

        if (isVoice)
        {
          float s = 0.0f;
          bool voiceDone = false;
          if (! msg.empty())
          {
            const int len = (int) msg.size();
            if (voicePos_ >= (double) len)
            {
              voiceDone = true;
            }
            else
            {
              const int idx = juce::jlimit(0, len - 1, (int) voicePos_);
              s = msg[(size_t) idx] * currentGainLin_;
              voicePos_ += messageSampleRate_ / sampleRate_;
              if (voicePos_ >= (double) len)
                voiceDone = true;
            }
          }
          else
          {
            const double hz = leftSide ? 880.0 : 660.0;
            const double maxBeep = sampleRate_ * 0.4;
            const double inc = juce::MathConstants<double>::twoPi * hz / sampleRate_;
            s = (float) (std::sin(phase_) * (double) currentGainLin_ * 0.35);
            phase_ += inc;
            if (phase_ > juce::MathConstants<double>::twoPi)
              phase_ -= juce::MathConstants<double>::twoPi;
            voicePos_ += 1.0;
            if (voicePos_ >= maxBeep)
              voiceDone = true;
          }

          if (juce::isPositiveAndBelow(targetCh, chans))
            buffer.addSample(targetCh, i, s);
          else if (chans == 1)
            buffer.addSample(0, i, s);

          if (voiceDone)
          {
            advanceSoundcheckPhase();
            continue;
          }
          break;
        }

        if (pinkSamplesLeft_ <= 0)
        {
          advanceSoundcheckPhase();
          continue;
        }

        const float s = nextNoiseSample(true);
        if (juce::isPositiveAndBelow(targetCh, chans))
          buffer.addSample(targetCh, i, s);
        else if (chans == 1)
          buffer.addSample(0, i, s);
        --pinkSamplesLeft_;
        if (pinkSamplesLeft_ <= 0)
          advanceSoundcheckPhase();
        break;
      }
    }
    return;
  }

  if (kind_ == TestToneKind::Sine)
  {
    for (int i = 0; i < n; ++i)
    {
      ramp();
      const double hz = frequencyHz_.load(std::memory_order_relaxed);
      const double inc = juce::MathConstants<double>::twoPi * hz / sampleRate_;
      const float s = (float) (std::sin(phase_) * (double) currentGainLin_);
      phase_ += inc;
      if (phase_ > juce::MathConstants<double>::twoPi)
        phase_ -= juce::MathConstants<double>::twoPi;
      writeSample(buffer, i, s, channelMask_);
    }
    return;
  }

  const bool pink = kind_ == TestToneKind::Pink;
  for (int i = 0; i < n; ++i)
  {
    ramp();
    writeSample(buffer, i, nextNoiseSample(pink), channelMask_);
  }
}
}
