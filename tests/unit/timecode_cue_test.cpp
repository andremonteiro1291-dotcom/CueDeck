#include "sync/LtcRoundTrip.h"

#include <iostream>
#include <optional>

#include <juce_core/juce_core.h>

static std::optional<cuedeck::sync::TimecodeFrame> parseTimecodePath(const juce::String& path, int defaultRate)
{
  auto parts = juce::StringArray::fromTokens(path, ":;", "");
  parts.removeEmptyStrings();
  if (parts.size() < 4)
    return std::nullopt;
  cuedeck::sync::TimecodeFrame f;
  f.hours = parts[0].getIntValue();
  f.minutes = parts[1].getIntValue();
  f.seconds = parts[2].getIntValue();
  f.frames = parts[3].getIntValue();
  f.frameRate = defaultRate > 0 ? defaultRate : 25;
  if (f.hours < 0 || f.minutes < 0 || f.minutes > 59 || f.seconds < 0 || f.seconds > 59
      || f.frames < 0)
    return std::nullopt;
  return f;
}

int main()
{
  auto f = parseTimecodePath("01:02:03:04", 25);
  if (! f || f->hours != 1 || f->minutes != 2 || f->seconds != 3 || f->frames != 4)
  {
    std::cerr << "parse Timecode falhou\n";
    return 1;
  }
  if (parseTimecodePath("bad", 25))
  {
    std::cerr << "path inválido aceite\n";
    return 1;
  }
  std::cout << "timecode_cue_ok\n";
  return 0;
}
