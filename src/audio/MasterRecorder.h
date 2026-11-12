#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

#include <cstdint>
#include <memory>

namespace cuedeck::audio
{
/** Grava masters pós-fader para WAV numa thread de disco. O callback só empurra amostras. */
class MasterRecorder
{
public:
  MasterRecorder();
  ~MasterRecorder();

  MasterRecorder(const MasterRecorder&) = delete;
  MasterRecorder& operator=(const MasterRecorder&) = delete;

  bool start(const juce::File& directory,
             const juce::StringArray& busIds,
             int sampleRate,
             int bitDepth,
             juce::String& error);
  void stop();
  void cancel();

  bool isRecording() const noexcept;
  juce::String status() const;
  std::int64_t droppedFrames() const noexcept;

  /** LTC fica de fora mesmo que o id esteja na lista. Click e preview só entram se forem pedidos. */
  bool shouldRecordBus(const juce::String& busId, const juce::String* role) const noexcept;
  void pushStereo(const float* interleaved, int numFrames) noexcept;

private:
  struct Impl;
  std::unique_ptr<Impl> impl;
};
}
