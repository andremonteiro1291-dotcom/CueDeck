#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/Localization.h"
#include "app/Utf8.h"

namespace cuedeck::ui::cue_entry
{
/** Chaves internas persistidas (ProjectStore / JSON). */
inline bool isManual(const juce::String& key)
{
  return key.isEmpty() || key.equalsIgnoreCase("Manual") || key.equalsIgnoreCase("GO");
}

inline bool isContinue(const juce::String& key)
{
  return key.equalsIgnoreCase("AutoContinue")
      || key.equalsIgnoreCase("Auto-Continue")
      || key.equalsIgnoreCase("Auto-continua")
      || key.equalsIgnoreCase("Continue");
}

inline bool isFollow(const juce::String& key)
{
  return key.equalsIgnoreCase("AutoFollow")
      || key.equalsIgnoreCase("Auto-Follow")
      || key.equalsIgnoreCase("Auto-segue")
      || key.equalsIgnoreCase("Follow");
}

inline bool isTime(const juce::String& key)
{
  return key.equalsIgnoreCase("Time")
      || key.equalsIgnoreCase("TIME")
      || key.equalsIgnoreCase("AutoTime");
}

/** 1=GO, 2=Continue, 3=Follow, 4=TIME, 99=desconhecido. */
inline int idForKey(const juce::String& key)
{
  if (isContinue(key))
    return 2;
  if (isFollow(key))
    return 3;
  if (isTime(key))
    return 4;
  if (isManual(key))
    return 1;
  return 99;
}

inline juce::String keyForId(int id)
{
  switch (id)
  {
    case 2: return "AutoContinue";
    case 3: return "AutoFollow";
    case 4: return "Time";
    default: return "Manual";
  }
}

inline juce::String sectionLabel()
{
  return cuedeck::tr("cues.entry", u8"Entrada");
}

inline juce::String displayLabel(const juce::String& key)
{
  if (isContinue(key))
    return cuedeck::tr("cues.entry.continue", u8"Continue");
  if (isFollow(key))
    return cuedeck::tr("cues.entry.follow", u8"Follow");
  if (isTime(key))
    return cuedeck::tr("cues.entry.time", u8"TIME");
  if (isManual(key))
    return cuedeck::tr("cues.entry.go", u8"GO");
  return key;
}

inline juce::String description(const juce::String& key)
{
  if (isContinue(key))
    return cuedeck::tr(
        "cues.entry.continue.desc",
        u8"Entrada automática no mesmo instante do GO da cue anterior, sem esperar o fim.");
  if (isFollow(key))
    return cuedeck::tr(
        "cues.entry.follow.desc",
        u8"Entrada automática quando a cue anterior termina os fades.");
  if (isTime(key))
    return cuedeck::tr(
        "cues.entry.time.desc",
        u8"Como Continue, mas com atraso (tempo de entrada). GO manual nesta cue ignora o atraso. 0 s = Continue.");
  if (isManual(key))
    return cuedeck::tr(
        "cues.entry.go.desc",
        u8"Entrada manual — o operador dá o GO.");
  return {};
}

inline juce::String tooltipAll()
{
  return displayLabel("Manual") + ": " + description("Manual") + "\n"
       + displayLabel("AutoFollow") + ": " + description("AutoFollow") + "\n"
       + displayLabel("AutoContinue") + ": " + description("AutoContinue") + "\n"
       + displayLabel("Time") + ": " + description("Time");
}

/**
 * ComboBox de modo de entrada — popup JUCE standard (sem CustomComponent).
 */
class ComboBox final : public juce::ComboBox
{
public:
  void refillStandardItems()
  {
    clear(juce::dontSendNotification);
    addItem(displayLabel("Manual"), 1);
    addItem(displayLabel("AutoContinue"), 2);
    addItem(displayLabel("AutoFollow"), 3);
    addItem(displayLabel("Time"), 4);
  }
};
}
