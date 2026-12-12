#include "ui/views/CueInspector.h"
#include "app/Utf8.h"

#include "media/MediaImporter.h"
#include "media/MediaLibrary.h"
#include "ui/LookAndFeelTokens.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>

namespace cuedeck::ui
{
namespace
{
constexpr int kInsetX = 14;
constexpr int kInsetY = 12;
constexpr int kHeaderH = 22;
constexpr int kGapS = 6;
constexpr int kMetaH = 24;
constexpr int kLabelH = 16;
constexpr int kEditorH = 28;
constexpr int kGapM = 8;
constexpr int kMediaH = 18;
constexpr int kWaveH = 92;
constexpr int kAfterWave = 12;
constexpr int kRegionGap = 4;
constexpr int kSliderH = 22;
constexpr int kReadoutW = 72;
constexpr int kLoopH = 26;
constexpr int kComboH = 28;
constexpr int kHintH = 14;
constexpr int kStemsWarnH = 16;
constexpr int kSendsH = 20;
constexpr int kMemberRowH = 24;
constexpr int kAddMemberH = 32;
constexpr int kSwatchH = 22;
constexpr int kNotesH = 44;
constexpr double kSecondsMatch = 0.001;
constexpr double kFadeMatch = 0.05;



int groupModeItemId(const juce::String& stored)
{
  if (stored.equalsIgnoreCase("Sequential") || stored.equalsIgnoreCase("Sequencial"))
    return 2;
  if (stored.equalsIgnoreCase("Stems"))
    return 3;
  return 1;
}

juce::String groupModeFromItem(int itemId)
{
  if (itemId == 2)
    return "Sequential";
  if (itemId == 3)
    return "Stems";
  return "Parallel";
}


double parseSeconds(const juce::String& text)
{
  auto trimmed = text.trim().replaceCharacter(',', '.');
  if (trimmed.isEmpty())
    return 0.0;
  return juce::jmax(0.0, trimmed.getDoubleValue());
}

juce::String formatSeconds(double sec)
{
  return juce::String(juce::jmax(0.0, sec), 2);
}

void normaliseSecondsEditor(juce::TextEditor& editor)
{
  const auto formatted = formatSeconds(parseSeconds(editor.getText()));
  if (editor.getText() != formatted)
    editor.setText(formatted, juce::dontSendNotification);
}

// fadeSec é o fade-out antigo. Se fadeOutSec ainda não foi gravado, mostra fadeSec.
double displayedFadeOut(const cuedeck::persistence::CueDefinition& cue)
{
  if (cue.fadeOutSec > 0.0)
    return cue.fadeOutSec;
  return juce::jmax(0.0, cue.fadeSec);
}

bool sameSends(const std::vector<cuedeck::persistence::BusSend>& a,
               const std::vector<cuedeck::persistence::BusSend>& b)
{
  if (a.size() != b.size())
    return false;
  for (size_t i = 0; i < a.size(); ++i)
    if (a[i].busId != b[i].busId || std::abs(a[i].gainDb - b[i].gainDb) >= 0.05)
      return false;
  return true;
}

int transitionToId(const juce::String& key)
{
  if (key.equalsIgnoreCase("AutoContinue") || key.equalsIgnoreCase("Auto-Continue"))
    return 2;
  if (key.equalsIgnoreCase("AutoFollow") || key.equalsIgnoreCase("Auto-Follow")
      || key.equalsIgnoreCase("Follow"))
    return 3;
  if (key.isEmpty() || key.equalsIgnoreCase("Manual"))
    return 1;
  return 99;
}

bool isChildListType(const juce::String& type)
{
  const auto key = type.trim();
  return key.equalsIgnoreCase("Group") || key.equalsIgnoreCase("Playlist");
}

bool isPathEditableType(const juce::String& type)
{
  const auto key = type.trim();
  return key.equalsIgnoreCase("MidiSend")
      || key.equalsIgnoreCase("Timecode")
      || key.equalsIgnoreCase("Snapshot")
      || key.equalsIgnoreCase("Recall")
      || key.equalsIgnoreCase("SnapshotRecall");
}

juce::String formatSends(const std::vector<cuedeck::persistence::BusSend>& sends)
{
  if (sends.empty())
    return cuedeck::u8s(u8"Envios: —");

  juce::StringArray parts;
  for (const auto& send : sends)
    parts.add(send.busId + " " + juce::String(send.gainDb, 1) + " dB");
  return "Envios: " + parts.joinIntoString(", ");
}

struct FlagGuard
{
  bool& flag;
  explicit FlagGuard(bool& f) noexcept : flag(f) { flag = true; }
  ~FlagGuard() { flag = false; }
  FlagGuard(const FlagGuard&) = delete;
  FlagGuard& operator=(const FlagGuard&) = delete;
};
}

void CueInspector::SecondsField::focusLost(juce::Component::FocusChangeType cause)
{
  juce::TextEditor::focusLost(cause);
  if (onCommit)
    onCommit();
}

bool CueInspector::SecondsField::keyPressed(const juce::KeyPress& key)
{
  if (key == juce::KeyPress::returnKey)
  {
    if (onCommit)
      onCommit();
    return true;
  }
  return juce::TextEditor::keyPressed(key);
}

CueInspector::~CueInspector()
{
  numberEditor.onReturnKey = nullptr;
  numberEditor.onCommit = nullptr;
  nameEditor.onReturnKey = nullptr;
  nameEditor.onCommit = nullptr;
  notesEditor.onCommit = nullptr;
  mediaPathEditor.onReturnKey = nullptr;
  mediaPathEditor.onCommit = nullptr;
  startEditor.onCommit = nullptr;
  endEditor.onCommit = nullptr;
  durationEditor.onCommit = nullptr;
  gainSlider.onValueChange = nullptr;
  gainSlider.onDragStart = nullptr;
  gainSlider.onDragEnd = nullptr;
  fadeInSlider.onValueChange = nullptr;
  fadeInSlider.onDragStart = nullptr;
  fadeInSlider.onDragEnd = nullptr;
  fadeSlider.onValueChange = nullptr;
  fadeSlider.onDragStart = nullptr;
  fadeSlider.onDragEnd = nullptr;
  loopToggle.onClick = nullptr;
  stopPreviousToggle.onClick = nullptr;
  enabledToggle.onClick = nullptr;
  transitionCombo.onChange = nullptr;
  addMemberButton.onClick = nullptr;
  groupModeCombo.onChange = nullptr;
  for (auto* row : memberRows)
  {
    row->removeButton.onClick = nullptr;
    row->upButton.onClick = nullptr;
    row->downButton.onClick = nullptr;
  }
}

CueInspector::MemberRow::MemberRow()
{
  title.setJustificationType(juce::Justification::centredLeft);
  title.setFont(juce::FontOptions(12.0f));
  title.setColour(juce::Label::textColourId, tokens::text);
  title.setMinimumHorizontalScale(0.6f);
  addAndMakeVisible(title);

  auto styleMove = [](juce::TextButton& b, const juce::String& text)
  {
    b.setButtonText(text);
    b.setWantsKeyboardFocus(false);
    b.setMouseClickGrabsKeyboardFocus(false);
    b.setColour(juce::TextButton::buttonColourId, tokens::surface);
    b.setColour(juce::TextButton::textColourOffId, tokens::text);
  };
  styleMove(upButton, juce::CharPointer_UTF8("\xe2\x96\xb2"));   // ▲
  styleMove(downButton, juce::CharPointer_UTF8("\xe2\x96\xbc")); // ▼
  upButton.setTooltip(cuedeck::u8s(u8"Subir na ordem do grupo (bloqueado em Espetáculo)"));
  downButton.setTooltip(cuedeck::u8s(u8"Descer na ordem do grupo (bloqueado em Espetáculo)"));
  addAndMakeVisible(upButton);
  addAndMakeVisible(downButton);

  removeButton.setButtonText(cuedeck::u8s(u8"Remover"));
  removeButton.setTooltip(cuedeck::u8s(
      u8"Remover do grupo — a cue permanece na lista (atalho candidato: Ctrl+Shift+X)"));
  removeButton.setWantsKeyboardFocus(false);
  removeButton.setMouseClickGrabsKeyboardFocus(false);
  removeButton.setColour(juce::TextButton::buttonColourId, tokens::surface);
  removeButton.setColour(juce::TextButton::textColourOffId, tokens::danger);
  addAndMakeVisible(removeButton);
}

void CueInspector::MemberRow::resized()
{
  auto row = getLocalBounds();
  removeButton.setBounds(row.removeFromRight(76).reduced(0, 1));
  row.removeFromRight(4);
  downButton.setBounds(row.removeFromRight(22).reduced(0, 1));
  row.removeFromRight(2);
  upButton.setBounds(row.removeFromRight(22).reduced(0, 1));
  row.removeFromRight(6);
  title.setBounds(row);
}

CueInspector::ColourSwatchBar::ColourSwatchBar()
{
  // Paleta alinhada com cues demo e tokens da UI.
  palette.add("39BFD0");
  palette.add("A78BFA");
  palette.add("E6B45D");
  palette.add("54C78A");
  palette.add("5B8DEF");
  palette.add("E85D5D");
  palette.add("A9B5C4");
  palette.add("F0F4F8");
  selected = palette[0];
}

void CueInspector::ColourSwatchBar::setSelectedHex(const juce::String& hex)
{
  auto clean = hex.trim().trimCharactersAtStart("#").toUpperCase();
  if (clean.length() != 6)
    clean = palette[0];
  if (selected == clean)
    return;
  selected = clean;
  repaint();
}

juce::String CueInspector::ColourSwatchBar::getTooltip()
{
  if (! enabledBar)
    return cuedeck::u8s(u8"Cor na lista — bloqueado em Espetáculo");
  return cuedeck::u8s(u8"Cor na lista — só visual; não afecta o GO");
}
void CueInspector::ColourSwatchBar::setEnabledBar(bool enabled)
{
  if (enabledBar == enabled)
    return;
  enabledBar = enabled;
  setAlpha(enabled ? 1.0f : 0.45f);
  repaint();
}

void CueInspector::ColourSwatchBar::paint(juce::Graphics& g)
{
  auto area = getLocalBounds();
  const int n = palette.size();
  if (n <= 0 || area.getWidth() <= 0)
    return;
  const int gap = 4;
  const int cell = juce::jmax(14, (area.getWidth() - gap * (n - 1)) / n);
  for (int i = 0; i < n; ++i)
  {
    const auto hex = palette[i];
    const auto colour = juce::Colour::fromString("FF" + hex);
    auto cellBounds = area.removeFromLeft(cell);
    if (i + 1 < n)
      area.removeFromLeft(gap);
    g.setColour(colour);
    g.fillRoundedRectangle(cellBounds.toFloat().reduced(0.5f), 3.0f);
    if (hex.equalsIgnoreCase(selected))
    {
      g.setColour(tokens::text);
      g.drawRoundedRectangle(cellBounds.toFloat().reduced(0.5f), 3.0f, 1.5f);
    }
    else
    {
      g.setColour(tokens::border);
      g.drawRoundedRectangle(cellBounds.toFloat().reduced(0.5f), 3.0f, 1.0f);
    }
  }
}

void CueInspector::ColourSwatchBar::mouseDown(const juce::MouseEvent& e)
{
  if (! enabledBar || ! onPick)
    return;
  auto area = getLocalBounds();
  const int n = palette.size();
  if (n <= 0)
    return;
  const int gap = 4;
  const int cell = juce::jmax(14, (area.getWidth() - gap * (n - 1)) / n);
  for (int i = 0; i < n; ++i)
  {
    auto cellBounds = area.removeFromLeft(cell);
    if (i + 1 < n)
      area.removeFromLeft(gap);
    if (cellBounds.contains(e.getPosition()))
    {
      setSelectedHex(palette[i]);
      onPick(palette[i]);
      return;
    }
  }
}

namespace
{
constexpr int kPeakBins = 480;

struct PeakBuild
{
  std::vector<float> min;
  std::vector<float> max;
  double durationSec = 0.0;
  bool missing = false;
  bool cancelled = false;
};

PeakBuild buildPeakOverview(const juce::String& mediaPath, const std::function<bool()>& shouldStop)
{
  PeakBuild out;
  const auto file = cuedeck::media::MediaLibrary::resolvePath(mediaPath);
  if (mediaPath.isEmpty() || ! file.existsAsFile())
  {
    out.missing = true;
    return out;
  }

  juce::AudioFormatManager formats;
  formats.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
  if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
  {
    out.missing = true;
    return out;
  }

  if (reader->numChannels <= 0)
  {
    out.missing = true;
    return out;
  }

  out.min.assign((size_t) kPeakBins, 0.0f);
  out.max.assign((size_t) kPeakBins, 0.0f);
  std::vector<char> seen((size_t) kPeakBins, 0);
  out.durationSec = (double) reader->lengthInSamples / reader->sampleRate;

  const int channels = juce::jmin(8, (int) reader->numChannels);
  constexpr int chunk = 8192;
  juce::AudioBuffer<float> buffer(channels, chunk);
  const auto total = reader->lengthInSamples;

  for (juce::int64 pos = 0; pos < total; pos += chunk)
  {
    if (shouldStop())
    {
      out.cancelled = true;
      return out;
    }

    const int count = (int) juce::jmin((juce::int64) chunk, total - pos);
    if (! reader->read(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), pos, count))
    {
      out.missing = true;
      return out;
    }

    for (int i = 0; i < count; ++i)
    {
      float lo = buffer.getSample(0, i);
      float hi = lo;
      for (int ch = 1; ch < channels; ++ch)
      {
        const float sample = buffer.getSample(ch, i);
        lo = juce::jmin(lo, sample);
        hi = juce::jmax(hi, sample);
      }

      int bin = (int) (((pos + i) * kPeakBins) / juce::jmax((juce::int64) 1, total));
      bin = juce::jlimit(0, kPeakBins - 1, bin);
      auto& slotMin = out.min[(size_t) bin];
      auto& slotMax = out.max[(size_t) bin];
      if (seen[(size_t) bin] == 0)
      {
        slotMin = lo;
        slotMax = hi;
        seen[(size_t) bin] = 1;
      }
      else
      {
        slotMin = juce::jmin(slotMin, lo);
        slotMax = juce::jmax(slotMax, hi);
      }
    }
  }

  return out;
}
}

CueInspector::WaveformPanel::WaveformPanel()
  : juce::Thread("CueWaveform")
{
}

CueInspector::WaveformPanel::~WaveformPanel()
{
  signalThreadShouldExit();
  workAvailable.signal();
  stopThread(4000);
}

void CueInspector::WaveformPanel::setMedia(const juce::String& mediaPath,
                                           double newStartSec,
                                           double newEndSec,
                                           bool hasCue)
{
  {
    const juce::ScopedLock sl(lock);
    startSec = juce::jmax(0.0, newStartSec);
    endSec = juce::jmax(0.0, newEndSec);
    active = hasCue;
  }

  if (! hasCue)
  {
    const juce::ScopedLock sl(lock);
    requestedPath.clear();
    ++requestId;
    peakMin.clear();
    peakMax.clear();
    fileDurationSec = 0.0;
    missing = false;
    loading = false;
    loadedPath.clear();
    repaint();
    return;
  }

  const auto file = cuedeck::media::MediaLibrary::resolvePath(mediaPath);
  if (mediaPath.isEmpty() || ! file.existsAsFile())
  {
    const juce::ScopedLock sl(lock);
    requestedPath.clear();
    ++requestId;
    peakMin.clear();
    peakMax.clear();
    fileDurationSec = 0.0;
    missing = true;
    loading = false;
    loadedPath = mediaPath;
    repaint();
    return;
  }

  bool alreadyLoaded = false;
  {
    const juce::ScopedLock sl(lock);
    alreadyLoaded = loadedPath == mediaPath && ! missing && ! peakMin.empty();
    if (alreadyLoaded)
      loading = false;
  }
  if (alreadyLoaded)
  {
    repaint();
    return;
  }

  {
    const juce::ScopedLock sl(lock);
    if (loading && requestedPath == mediaPath)
    {
      repaint();
      return;
    }
    requestedPath = mediaPath;
    ++requestId;
    loading = true;
    missing = false;
    peakMin.clear();
    peakMax.clear();
  }
  repaint();

  if (! isThreadRunning())
    startThread();
  workAvailable.signal();
}

void CueInspector::WaveformPanel::run()
{
  while (! threadShouldExit())
  {
    workAvailable.wait();
    if (threadShouldExit())
      break;

    for (;;)
    {
      juce::String path;
      int id = 0;
      {
        const juce::ScopedLock sl(lock);
        path = requestedPath;
        id = requestId;
      }

      if (path.isEmpty() || threadShouldExit())
        break;

      const auto built = buildPeakOverview(path, [this] { return threadShouldExit(); });
      if (threadShouldExit() || built.cancelled)
        break;

      bool publish = false;
      bool newer = false;
      {
        const juce::ScopedLock sl(lock);
        newer = requestId != id || path != requestedPath;
        if (! newer)
        {
          if (built.missing)
          {
            peakMin.clear();
            peakMax.clear();
            fileDurationSec = 0.0;
          }
          else
          {
            peakMin = built.min;
            peakMax = built.max;
            fileDurationSec = built.durationSec;
          }
          missing = built.missing;
          loading = false;
          loadedPath = path;
          publish = true;
        }
      }

      if (publish)
      {
        juce::Component::SafePointer<WaveformPanel> safe(this);
        juce::MessageManager::callAsync([safe]
        {
          if (safe != nullptr)
            safe->repaint();
        });
      }

      if (! newer)
        break;
    }
  }
}

void CueInspector::WaveformPanel::mouseDoubleClick(const juce::MouseEvent&)
{
  bool ask = false;
  {
    const juce::ScopedLock sl(lock);
    ask = active && missing;
  }
  if (ask && onActivateMissingFile)
    onActivateMissingFile();
}

void CueInspector::WaveformPanel::paint(juce::Graphics& g)
{
  std::vector<float> mins;
  std::vector<float> maxs;
  double duration = 0.0;
  double regionStart = 0.0;
  double regionEnd = 0.0;
  bool isActive = false;
  bool isMissing = false;
  {
    const juce::ScopedLock sl(lock);
    mins = peakMin;
    maxs = peakMax;
    duration = fileDurationSec;
    regionStart = startSec;
    regionEnd = endSec;
    isActive = active;
    isMissing = missing;
  }

  auto r = getLocalBounds().toFloat().reduced(1.0f);
  g.setColour(tokens::background);
  g.fillRoundedRectangle(r, 6.0f);
  g.setColour(tokens::border);
  g.drawRoundedRectangle(r, 6.0f, 1.0f);

  if (isActive && isMissing)
  {
    g.setColour(tokens::danger);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(cuedeck::u8s(u8"ficheiro em falta"),
               r.withTrimmedBottom(18).toNearestInt(),
               juce::Justification::centred,
               false);
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(cuedeck::u8s(u8"Duplo clique ou arraste da Biblioteca"),
               r.withTrimmedTop((int) r.getHeight() - 22).toNearestInt(),
               juce::Justification::centred,
               false);
    return;
  }

  if (mins.empty() || maxs.size() != mins.size() || duration <= 0.0)
    return;

  auto wave = r.reduced(8.0f, 14.0f);
  if (wave.getWidth() < 2.0f || wave.getHeight() < 2.0f)
    return;

  const float midY = wave.getCentreY();
  const float halfH = wave.getHeight() * 0.5f;
  const int columns = juce::jmax(1, (int) wave.getWidth());
  const int bins = (int) mins.size();
  const float colW = wave.getWidth() / (float) columns;

  g.setColour(tokens::accent.withAlpha(0.9f));
  for (int col = 0; col < columns; ++col)
  {
    const int first = col * bins / columns;
    const int last = juce::jmax(first + 1, (col + 1) * bins / columns);
    float lo = 0.0f;
    float hi = 0.0f;
    bool any = false;
    for (int bin = first; bin < last && bin < bins; ++bin)
    {
      if (! any)
      {
        lo = mins[(size_t) bin];
        hi = maxs[(size_t) bin];
        any = true;
      }
      else
      {
        lo = juce::jmin(lo, mins[(size_t) bin]);
        hi = juce::jmax(hi, maxs[(size_t) bin]);
      }
    }
    lo = juce::jlimit(-1.0f, 1.0f, lo);
    hi = juce::jlimit(-1.0f, 1.0f, hi);
    if (hi < lo)
      std::swap(hi, lo);

    const float yTop = midY - hi * halfH;
    const float yBottom = midY - lo * halfH;
    const float x = wave.getX() + (float) col * colW;
    g.fillRect(x, yTop, juce::jmax(1.0f, colW - 0.5f), juce::jmax(1.0f, yBottom - yTop));
  }

  const bool regionSet = regionStart > 0.0 || regionEnd > 0.0;
  if (regionSet)
  {
    const double end = regionEnd > 0.0 ? juce::jmin(regionEnd, duration) : duration;
    const double start = juce::jlimit(0.0, duration, regionStart);
    const float x0 = wave.getX() + (float) (start / duration) * wave.getWidth();
    const float x1 = wave.getX() + (float) (juce::jlimit(start, duration, end) / duration) * wave.getWidth();

    g.setColour(tokens::background.withAlpha(0.62f));
    if (x0 > wave.getX())
      g.fillRect(wave.getX(), wave.getY(), x0 - wave.getX(), wave.getHeight());
    if (x1 < wave.getRight())
      g.fillRect(x1, wave.getY(), wave.getRight() - x1, wave.getHeight());

    g.setColour(tokens::warning);
    g.drawLine(x0, wave.getY(), x0, wave.getBottom(), 1.5f);
    g.drawLine(x1, wave.getY(), x1, wave.getBottom(), 1.5f);
  }

  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(10.0f));
  g.drawText("00:00.0",
             (int) r.getX() + 6, (int) r.getBottom() - 14, 56, 12,
             juce::Justification::centredLeft, false);
  g.drawText(CueInspector::formatDuration(duration),
             (int) r.getRight() - 62, (int) r.getBottom() - 14, 56, 12,
             juce::Justification::centredRight, false);
}

void CueInspector::setShowLockedHint(bool locked)
{
  showLocked = locked;
  syncSends();
  headerLabel.setText(locked
                        ? cuedeck::u8s(u8"Inspetor da cue (Espetáculo — edição limitada)")
                        : juce::String("Inspetor da cue"),
                      juce::dontSendNotification);
  colourBar.setEnabledBar(! locked && current.has_value());
  notesEditor.setEnabled(! locked && current.has_value());
}

CueInspector::CueInspector()
{
  using namespace tokens;

  headerLabel.setText("Inspetor da cue", juce::dontSendNotification);
  headerLabel.setFont(juce::FontOptions(15.0f, juce::Font::bold));
  headerLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(headerLabel);

  cueMetaLabel.setText("Nenhum cue seleccionado", juce::dontSendNotification);
  cueMetaLabel.setFont(juce::FontOptions(18.0f, juce::Font::bold));
  cueMetaLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(cueMetaLabel);

  mediaLabel.setText(cuedeck::u8s(u8"Ficheiro: —"), juce::dontSendNotification);
  mediaLabel.setColour(juce::Label::textColourId, textSecondary);
  mediaLabel.setFont(juce::FontOptions(12.0f));
  addAndMakeVisible(mediaLabel);

  mediaPathEditor.setMultiLine(false);
  mediaPathEditor.setReturnKeyStartsNewLine(false);
  mediaPathEditor.setScrollbarsShown(false);
  mediaPathEditor.setCaretVisible(true);
  mediaPathEditor.setPopupMenuEnabled(true);
  mediaPathEditor.setFont(juce::Font(juce::FontOptions(13.0f)));
  mediaPathEditor.setIndents(8, 4);
  mediaPathEditor.setColour(juce::TextEditor::backgroundColourId, surface);
  mediaPathEditor.setColour(juce::TextEditor::textColourId, text);
  mediaPathEditor.setColour(juce::TextEditor::outlineColourId, border);
  mediaPathEditor.setColour(juce::TextEditor::focusedOutlineColourId, accent);
  mediaPathEditor.setTooltip(cuedeck::u8s(
      u8"Caminho relativo (PathSafety rejeita .. / absolutos) — MidiSend/Timecode/Snapshot usam este campo como parâmetro"));
  mediaPathEditor.onReturnKey = [this] { commitMediaPath(); };
  mediaPathEditor.onCommit = [this] { commitMediaPath(); };
  addChildComponent(mediaPathEditor);

  addAndMakeVisible(waveform);
  waveform.onActivateMissingFile = [this]
  {
    if (onRequestAssignMedia)
      onRequestAssignMedia();
  };

  auto styleLabel = [](juce::Label& label, const juce::String& title)
  {
    label.setText(title, juce::dontSendNotification);
    label.setColour(juce::Label::textColourId, tokens::textSecondary);
    label.setFont(juce::FontOptions(12.0f));
  };

  auto styleReadout = [this](juce::Label& label)
  {
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::backgroundColourId, tokens::surface);
    label.setColour(juce::Label::textColourId, tokens::text);
    label.setColour(juce::Label::outlineColourId, tokens::border);
    label.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    addAndMakeVisible(label);
  };

  auto styleSlider = [](juce::Slider& slider)
  {
    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour(juce::Slider::backgroundColourId, tokens::surface);
    slider.setColour(juce::Slider::trackColourId, tokens::accent);
    slider.setColour(juce::Slider::thumbColourId, tokens::text);
  };

  auto bindDrag = [this](juce::Slider& slider)
  {
    slider.onDragStart = [this] { sliderHeld = true; };
    slider.onDragEnd = [this] { sliderHeld = false; };
  };

  auto styleCombo = [](juce::ComboBox& box)
  {
    box.setColour(juce::ComboBox::backgroundColourId, tokens::surface);
    box.setColour(juce::ComboBox::outlineColourId, tokens::border);
    box.setColour(juce::ComboBox::textColourId, tokens::text);
    box.setColour(juce::ComboBox::arrowColourId, tokens::textSecondary);
  };

  styleLabel(nameLabel, cuedeck::u8s(u8"Nº · Nome"));
  styleLabel(colourLabel, cuedeck::u8s(u8"Cor na lista"));
  styleLabel(notesLabel, cuedeck::u8s(u8"Notas"));
  styleLabel(startLabel, cuedeck::u8s(u8"Início (s)"));
  styleLabel(endLabel, "Fim (s)");
  styleLabel(durationLabel, cuedeck::u8s(u8"Duração (s)"));
  styleLabel(fadeInLabel, "Fade-in");
  styleLabel(fadeLabel, "Fade-out");
  styleLabel(gainLabel, "Ganho");
  styleLabel(outputLabel, cuedeck::u8s(u8"Saída"));
  styleLabel(transitionLabel, cuedeck::u8s(u8"Transição"));
  addAndMakeVisible(nameLabel);
  addAndMakeVisible(colourLabel);
  colourBar.onPick = [this](const juce::String& hex)
  {
    if (suppressNotify || ! current.has_value() || ! onColourChanged)
      return;
    onColourChanged(current->id, hex);
  };
  addAndMakeVisible(colourBar);
  addAndMakeVisible(notesLabel);
  notesEditor.setMultiLine(true);
  notesEditor.setReturnKeyStartsNewLine(true);
  notesEditor.setScrollbarsShown(true);
  notesEditor.setCaretVisible(true);
  notesEditor.setPopupMenuEnabled(true);
  notesEditor.setFont(juce::Font(juce::FontOptions(13.0f)));
  notesEditor.setIndents(8, 4);
  notesEditor.setColour(juce::TextEditor::backgroundColourId, tokens::surface);
  notesEditor.setColour(juce::TextEditor::textColourId, tokens::text);
  notesEditor.setColour(juce::TextEditor::outlineColourId, tokens::border);
  notesEditor.setColour(juce::TextEditor::focusedOutlineColourId, tokens::accent);
  notesEditor.setTooltip(cuedeck::u8s(u8"Notas de ensaio — persistidas; não afectam o GO"));
  notesEditor.onCommit = [this] { commitCueNotes(); };
  addAndMakeVisible(notesEditor);
  addAndMakeVisible(startLabel);
  addAndMakeVisible(endLabel);
  addChildComponent(durationLabel);
  addAndMakeVisible(fadeInLabel);
  addAndMakeVisible(fadeLabel);
  addAndMakeVisible(gainLabel);
  addAndMakeVisible(outputLabel);
  addAndMakeVisible(transitionLabel);

  regionLabel.setText(cuedeck::u8s(u8"Região"), juce::dontSendNotification);
  regionLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
  regionLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(regionLabel);

  endHintLabel.setText(cuedeck::u8s(u8"0 = até ao fim"), juce::dontSendNotification);
  endHintLabel.setColour(juce::Label::textColourId, textSecondary);
  endHintLabel.setFont(juce::FontOptions(11.0f));
  endHintLabel.setJustificationType(juce::Justification::centredLeft);
  endHintLabel.setTooltip(cuedeck::u8s(u8"End = 0 significa reproduzir até ao fim do ficheiro"));
  addAndMakeVisible(endHintLabel);

  auto styleNameLikeEditor = [&](juce::TextEditor& editor)
  {
    editor.setMultiLine(false);
    editor.setReturnKeyStartsNewLine(false);
    editor.setScrollbarsShown(false);
    editor.setCaretVisible(true);
    editor.setPopupMenuEnabled(true);
    editor.setFont(juce::Font(juce::FontOptions(14.0f)));
    editor.setIndents(8, 4);
    editor.setColour(juce::TextEditor::backgroundColourId, surface);
    editor.setColour(juce::TextEditor::textColourId, text);
    editor.setColour(juce::TextEditor::highlightColourId, accent.withAlpha(0.35f));
    editor.setColour(juce::TextEditor::highlightedTextColourId, text);
    editor.setColour(juce::TextEditor::outlineColourId, border);
    editor.setColour(juce::TextEditor::focusedOutlineColourId, accent);
    editor.setColour(juce::CaretComponent::caretColourId, text);
  };
  styleNameLikeEditor(numberEditor);
  numberEditor.setInputRestrictions(16, "0123456789.");
  numberEditor.setTooltip(cuedeck::u8s(u8"Número da cue (MSC Q_number). Preflight avisa duplicados."));
  numberEditor.setJustification(juce::Justification::centred);
  numberEditor.onReturnKey = [this] { commitCueNumber(); };
  numberEditor.onCommit = [this] { commitCueNumber(); };
  addAndMakeVisible(numberEditor);

  styleNameLikeEditor(nameEditor);
  nameEditor.setTooltip(cuedeck::u8s(u8"Nome da cue — visível na lista e no filtro Ctrl+F"));
  nameEditor.onReturnKey = [this] { commitCueName(); };
  nameEditor.onCommit = [this] { commitCueName(); };
  addAndMakeVisible(nameEditor);

  auto paintEditor = [](juce::TextEditor& editor)
  {
    editor.setColour(juce::TextEditor::backgroundColourId, tokens::surface);
    editor.setColour(juce::TextEditor::textColourId, tokens::text);
    editor.setColour(juce::TextEditor::highlightColourId, tokens::accent.withAlpha(0.35f));
    editor.setColour(juce::TextEditor::highlightedTextColourId, tokens::text);
    editor.setColour(juce::TextEditor::outlineColourId, tokens::border);
    editor.setColour(juce::TextEditor::focusedOutlineColourId, tokens::accent);
    editor.setColour(juce::CaretComponent::caretColourId, tokens::text);
  };

  auto configureSeconds = [this, paintEditor](SecondsField& editor)
  {
    auto* field = &editor;
    field->setMultiLine(false);
    field->setReturnKeyStartsNewLine(false);
    field->setScrollbarsShown(false);
    field->setCaretVisible(true);
    field->setPopupMenuEnabled(true);
    field->setSelectAllWhenFocused(true);
    field->setInputRestrictions(12, "0123456789.,");
    field->setFont(juce::Font(juce::FontOptions(13.0f)));
    field->setIndents(6, 4);
    paintEditor(*field);
    field->onCommit = [this, field]
    {
      normaliseSecondsEditor(*field);
      emitRegion();
    };
    addAndMakeVisible(*field);
  };
  configureSeconds(startEditor);
  configureSeconds(endEditor);
  configureSeconds(durationEditor);
  startEditor.setTooltip(cuedeck::u8s(u8"Início da região no ficheiro (s)"));
  endEditor.setTooltip(cuedeck::u8s(u8"Fim da região no ficheiro (s)"));
  durationEditor.setTooltip(cuedeck::u8s(u8"Duração Wait/Fade (s) — só tipos que a usam"));
  durationEditor.onCommit = [this]
  {
    normaliseSecondsEditor(durationEditor);
    emitDuration();
  };
  durationLabel.setVisible(false);
  durationEditor.setVisible(false);

  gainSlider.setRange(-60.0, 12.0, 0.1);
  styleSlider(gainSlider);
  bindDrag(gainSlider);
  gainSlider.setTooltip(cuedeck::u8s(u8"Ganho da cue (dB) — aplicado no disparo"));
  gainSlider.onValueChange = [this]
  {
    gainValueLabel.setText(juce::String(gainSlider.getValue(), 1) + " dB",
                           juce::dontSendNotification);
    emitGainFade();
  };
  addAndMakeVisible(gainSlider);

  fadeInSlider.setRange(0.0, 30.0, 0.1);
  styleSlider(fadeInSlider);
  bindDrag(fadeInSlider);
  fadeInSlider.setDoubleClickReturnValue(true, 0.0);
  fadeInSlider.setTooltip(cuedeck::u8s(u8"Fade-in (s) — duplo clique = 0"));
  fadeInSlider.onValueChange = [this]
  {
    fadeInValueLabel.setText(juce::String(fadeInSlider.getValue(), 1) + " s",
                             juce::dontSendNotification);
    emitRegion();
  };
  addAndMakeVisible(fadeInSlider);

  fadeSlider.setRange(0.0, 30.0, 0.1);
  styleSlider(fadeSlider);
  bindDrag(fadeSlider);
  fadeSlider.setDoubleClickReturnValue(true, 0.0);
  fadeSlider.setTooltip(cuedeck::u8s(u8"Fade-out (s) — duplo clique = 0"));
  fadeSlider.onValueChange = [this]
  {
    fadeValueLabel.setText(juce::String(fadeSlider.getValue(), 1) + " s",
                           juce::dontSendNotification);
    emitGainFade();
    emitRegion();
  };
  addAndMakeVisible(fadeSlider);

  styleReadout(gainValueLabel);
  styleReadout(fadeInValueLabel);
  styleReadout(fadeValueLabel);

  loopToggle.setButtonText("Repetir");
  loopToggle.setClickingTogglesState(true);
  loopToggle.setColour(juce::ToggleButton::textColourId, text);
  loopToggle.setColour(juce::ToggleButton::tickColourId, accent);
  loopToggle.setColour(juce::ToggleButton::tickDisabledColourId, textSecondary);
  loopToggle.setTooltip(cuedeck::u8s(u8"Repetir a região Start–End até Stop/PANIC"));
  loopToggle.onClick = [this] { emitRegion(); };
  addAndMakeVisible(loopToggle);

  stopPreviousToggle.setButtonText(cuedeck::u8s(u8"Parar anterior no GO"));
  stopPreviousToggle.setClickingTogglesState(true);
  stopPreviousToggle.setColour(juce::ToggleButton::textColourId, text);
  stopPreviousToggle.setColour(juce::ToggleButton::tickColourId, accent);
  stopPreviousToggle.setColour(juce::ToggleButton::tickDisabledColourId, textSecondary);
  stopPreviousToggle.setTooltip(cuedeck::u8s(
      u8"No GO desta cue, faz fade-out das cues da lista já a tocar (pads e PREVIEW ficam)."));
  stopPreviousToggle.onClick = [this]
  {
    if (suppressNotify || ! current.has_value() || ! onStopPreviousOnGoChanged)
      return;
    const bool value = stopPreviousToggle.getToggleState();
    current->stopPreviousOnGo = value;
    onStopPreviousOnGoChanged(current->id, value);
  };
  addAndMakeVisible(stopPreviousToggle);

  enabledToggle.setButtonText(cuedeck::u8s(u8"Cue activa"));
  enabledToggle.setClickingTogglesState(true);
  enabledToggle.setColour(juce::ToggleButton::textColourId, text);
  enabledToggle.setColour(juce::ToggleButton::tickColourId, accent);
  enabledToggle.setColour(juce::ToggleButton::tickDisabledColourId, textSecondary);
  enabledToggle.setTooltip(cuedeck::u8s(
      u8"Desligada: a cue é saltada na standby e no GO."));
  enabledToggle.onClick = [this]
  {
    if (suppressNotify || ! current.has_value() || ! onEnabledChanged)
      return;
    const bool value = enabledToggle.getToggleState();
    current->enabled = value;
    onEnabledChanged(current->id, value);
  };
  addAndMakeVisible(enabledToggle);

  editAudioButton.setButtonText(cuedeck::u8s(u8"Editar áudio"));
  editAudioButton.setTooltip(cuedeck::u8s(u8"Abrir editor de áudio desta cue"));
  editAudioButton.onClick = [this]
  {
    if (onEditAudio)
      onEditAudio();
  };
  addAndMakeVisible(editAudioButton);

  analyseAudioButton.setButtonText(cuedeck::u8s(u8"Analisar áudio"));
  analyseAudioButton.setTooltip(cuedeck::u8s(u8"Estimativa LUFS / true-peak (offline)"));
  analyseAudioButton.onClick = [this]
  {
    if (onAnalyseLoudness)
      onAnalyseLoudness();
  };
  addAndMakeVisible(analyseAudioButton);

  cueEqBypassToggle.setButtonText(cuedeck::u8s(u8"Bypass EQ/FX da cue"));
  cueEqBypassToggle.setClickingTogglesState(true);
  cueEqBypassToggle.setColour(juce::ToggleButton::textColourId, text);
  cueEqBypassToggle.setColour(juce::ToggleButton::tickColourId, accent);
  cueEqBypassToggle.onClick = [this]
  {
    if (suppressNotify || ! current.has_value() || ! onCueEqBypassChanged)
      return;
    onCueEqBypassChanged(current->id, cueEqBypassToggle.getToggleState());
  };
  addAndMakeVisible(cueEqBypassToggle);

  styleLabel(rehearsalLabel, cuedeck::u8s(u8"Marcas de ensaio"));
  addAndMakeVisible(rehearsalLabel);
  styleCombo(rehearsalCombo);
  addAndMakeVisible(rehearsalCombo);
  addRehearsalButton.setButtonText(cuedeck::u8s(u8"Adicionar marca"));
  addRehearsalButton.onClick = [this]
  {
    if (! current.has_value() || ! onAddRehearsalMark)
      return;
    const double t = current->startSec;
    onAddRehearsalMark(current->id, cuedeck::u8s(u8"Marca"), t);
  };
  addAndMakeVisible(addRehearsalButton);
  rehearseFromButton.setButtonText(cuedeck::u8s(u8"Ensaiar a partir daqui"));
  rehearseFromButton.onClick = [this]
  {
    if (! current.has_value() || ! onRehearseFromMark)
      return;
    const int idx = rehearsalCombo.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow(idx, (int) current->rehearsalMarks.size()))
      return;
    onRehearseFromMark(current->id, current->rehearsalMarks[(size_t) idx].timeSec);
  };
  addAndMakeVisible(rehearseFromButton);

  styleCombo(transitionCombo);

  transitionCombo.addItem("Manual", 1);
  transitionCombo.addItem("Auto-continua", 2);
  transitionCombo.addItem("Auto-segue", 3);
  transitionCombo.setSelectedId(1, juce::dontSendNotification);
  transitionCombo.setTooltip(cuedeck::u8s(
      u8"Manual = espera GO; Auto-continua = GO seguinte; Auto-segue = sem GO após o fim"));
  transitionCombo.onChange = [this]
  {
    if (suppressNotify)
      return;
    emitRegion();
  };
  addAndMakeVisible(transitionCombo);

  sendsLabel.setColour(juce::Label::textColourId, textSecondary);
  sendsLabel.setFont(juce::FontOptions(12.0f));
  sendsLabel.setJustificationType(juce::Justification::centredLeft);
  sendsLabel.setMinimumHorizontalScale(0.7f);
  sendsLabel.setTooltip(cuedeck::u8s(u8"Envios busSends do JSON — só leitura aqui; altere pela Saída (bloqueado em Espetáculo)"));
  addAndMakeVisible(sendsLabel);

  groupModeLabel.setText(cuedeck::u8s(u8"Modo do grupo"), juce::dontSendNotification);
  groupModeLabel.setFont(juce::FontOptions(12.0f));
  groupModeLabel.setColour(juce::Label::textColourId, textSecondary);
  addChildComponent(groupModeLabel);

  groupModeCombo.addItem(cuedeck::u8s(u8"Paralelo"), 1);
  groupModeCombo.addItem(cuedeck::u8s(u8"Sequencial"), 2);
  groupModeCombo.addItem(cuedeck::u8s(u8"Stems"), 3);
  groupModeCombo.setSelectedId(1, juce::dontSendNotification);
  groupModeCombo.setTooltip(cuedeck::u8s(
      u8"Paralelo = todos juntos; Sequencial = um a um; Stems = gravado mas GO não toca (sem cursor único)"));
  groupModeCombo.setColour(juce::ComboBox::backgroundColourId, surface);
  groupModeCombo.setColour(juce::ComboBox::textColourId, text);
  groupModeCombo.setColour(juce::ComboBox::outlineColourId, border);
  groupModeCombo.setColour(juce::ComboBox::arrowColourId, textSecondary);
  groupModeCombo.onChange = [this]
  {
    if (suppressNotify || ! current.has_value() || ! onGroupModeChanged)
      return;
    const auto mode = groupModeFromItem(groupModeCombo.getSelectedId());
    if (current->groupMode.equalsIgnoreCase(mode))
      return;
    onGroupModeChanged(current->id, mode);
  };
  addChildComponent(groupModeCombo);

  groupModeWarnLabel.setText(
      cuedeck::u8s(u8"Stems: um cursor — ainda não ligado ao motor."),
      juce::dontSendNotification);
  groupModeWarnLabel.setFont(juce::FontOptions(11.0f));
  groupModeWarnLabel.setColour(juce::Label::textColourId, tokens::warning);
  groupModeWarnLabel.setJustificationType(juce::Justification::centredLeft);
  groupModeWarnLabel.setMinimumHorizontalScale(0.7f);
  addChildComponent(groupModeWarnLabel);

  typeHintLabel.setFont(juce::FontOptions(11.0f));
  typeHintLabel.setColour(juce::Label::textColourId, tokens::warning);
  typeHintLabel.setJustificationType(juce::Justification::centredLeft);
  typeHintLabel.setMinimumHorizontalScale(0.7f);
  typeHintLabel.setTooltip(cuedeck::u8s(u8"Aviso do tipo seleccionado (Stems/OSC/etc.) — limitações honestas, não marketing"));
  addChildComponent(typeHintLabel);

  membersLabel.setText(cuedeck::u8s(u8"Membros"), juce::dontSendNotification);
  membersLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
  membersLabel.setColour(juce::Label::textColourId, text);
  addChildComponent(membersLabel);

  emptyMembersLabel.setText(cuedeck::u8s(u8"sem membros"), juce::dontSendNotification);
  emptyMembersLabel.setFont(juce::FontOptions(12.0f));
  emptyMembersLabel.setColour(juce::Label::textColourId, textSecondary);
  addChildComponent(emptyMembersLabel);

  candidateLabel.setFont(juce::FontOptions(11.0f));
  candidateLabel.setColour(juce::Label::textColourId, textSecondary);
  candidateLabel.setJustificationType(juce::Justification::centredLeft);
  candidateLabel.setMinimumHorizontalScale(0.7f);
  addChildComponent(candidateLabel);

  addMemberButton.setButtonText(cuedeck::u8s(u8"Adicionar cue seleccionada ao grupo"));
  addMemberButton.setTooltip(cuedeck::u8s(
      u8"Adiciona a cue seleccionada na lista como membro deste grupo (bloqueado em Espetáculo)"));
  addMemberButton.setWantsKeyboardFocus(false);
  addMemberButton.setMouseClickGrabsKeyboardFocus(false);
  addMemberButton.setColour(juce::TextButton::buttonColourId, accent);
  addMemberButton.setColour(juce::TextButton::textColourOffId, background);
  addMemberButton.onClick = [this]
  {
    if (! current.has_value() || candidateId.isEmpty() || candidateId == current->id)
      return;
    auto ids = current->childCueIds;
    for (const auto& id : ids)
      if (id == candidateId)
        return;
    ids.push_back(candidateId);
    publishGroupChildren(std::move(ids));
  };
  addChildComponent(addMemberButton);

  generalTab.setButtonText("Geral");
  audioTab.setButtonText(cuedeck::u8s(u8"Áudio"));
  outputsTab.setButtonText(cuedeck::u8s(u8"Saídas"));
  notesTab.setButtonText("Notas");

  int tabIndex = 0;
  for (auto* tab : { &generalTab, &audioTab, &outputsTab, &notesTab })
  {
    const int index = tabIndex++;
    tab->setColour(juce::TextButton::buttonColourId, tokens::panel);
    tab->setColour(juce::TextButton::buttonOnColourId, tokens::surface);
    tab->setColour(juce::TextButton::textColourOffId, tokens::textSecondary);
    tab->setColour(juce::TextButton::textColourOnId, tokens::accent);
    tab->setClickingTogglesState(true);
    tab->setRadioGroupId(8251);
    tab->onClick = [this, index]
    {
      inspectorTab = index;
      if (auto* viewport = findParentComponentOfClass<juce::Viewport>()) viewport->setViewPosition(0, 0);
      resized();
    };
    addAndMakeVisible(*tab);
  }
  generalTab.setToggleState(true, juce::dontSendNotification);
  tabEmptyLabel.setColour(juce::Label::textColourId, tokens::textSecondary);
  tabEmptyLabel.setJustificationType(juce::Justification::centred);
  addChildComponent(tabEmptyLabel);
  syncControlsFromCue();
}

void CueInspector::paint(juce::Graphics& g)
{
  g.fillAll(tokens::panel);
  g.setColour(tokens::border);
  g.drawLine(0.0f, 0.0f, 0.0f, (float) getHeight(), 1.0f);
}

bool CueInspector::isInterestedInFileDrag(const juce::StringArray& files)
{
  for (const auto& f : files)
  {
    const auto ext = juce::File(f).getFileExtension().toLowerCase();
    if (cuedeck::media::MediaImporter::isSupportedExtension(ext))
      return true;
  }
  return false;
}

void CueInspector::filesDropped(const juce::StringArray& files, int, int)
{
  if (files.isEmpty() || ! onFileDropped)
    return;
  onFileDropped(juce::File(files[0]));
}

bool CueInspector::isInterestedInDragSource(const SourceDetails& dragSourceDetails)
{
  return dragSourceDetails.description.toString().startsWith("cuedeck-media:");
}

void CueInspector::itemDropped(const SourceDetails& dragSourceDetails)
{
  const auto desc = dragSourceDetails.description.toString();
  if (! desc.startsWith("cuedeck-media:") || onLibraryPathDropped == nullptr)
    return;
  onLibraryPathDropped(desc.fromFirstOccurrenceOf("cuedeck-media:", false, false));
}

int CueInspector::preferredContentHeight() const
{
  if (inspectorTab == 2) return 210 + (int) outputBuses.size() * 46;
  if (inspectorTab == 3) return 420;
  if (inspectorTab == 1) return 760;
  return 640 + groupBlockHeight();
}

void CueInspector::resized()
{
  if (layingOut) return;
  const juce::ScopedValueSetter<bool> layoutGuard(layingOut, true);
  std::vector<juce::Component::SafePointer<juce::Component>> children;
  for (auto* child : getChildren()) children.emplace_back(child);
  for (const auto& child : children) if (child != nullptr) child->setVisible(false);
  for (auto* row : memberRows) row->setVisible(false);
  auto area = getLocalBounds().reduced(20, 18);
  auto place = [&](juce::Component& component, int height)
  {
    component.setVisible(true);
    component.setBounds(area.removeFromTop(height));
  };
  headerLabel.setText("Propriedades", juce::dontSendNotification);
  place(headerLabel, 26);
  cueMetaLabel.setText(current
                         ? (current->number + cuedeck::u8s(u8"  ·  ") + current->name)
                         : cuedeck::u8s(u8"Nenhuma cue seleccionada"),
                       juce::dontSendNotification);
  place(cueMetaLabel, 24);
  area.removeFromTop(12);
  auto tabs = area.removeFromTop(32);
  const int tabWidth = tabs.getWidth() / 4;
  for (auto* tab : { &generalTab, &audioTab, &outputsTab, &notesTab })
  {
    tab->setVisible(true);
    tab->setBounds(tabs.removeFromLeft(tabWidth));
  }
  area.removeFromTop(24);
  if (! current)
  {
    tabEmptyLabel.setText("Selecione uma cue na lista.", juce::dontSendNotification);
    place(tabEmptyLabel, 80);
    return;
  }
  auto field = [&](juce::Label& label, juce::Component& editor, int height = 32)
  {
    place(label, 20);
    area.removeFromTop(4);
    place(editor, height);
    area.removeFromTop(18);
  };
  auto slider = [&](juce::Label& label, juce::Slider& control, juce::Label& value)
  {
    place(label, 20);
    auto row = area.removeFromTop(32);
    value.setVisible(true);
    value.setBounds(row.removeFromRight(70));
    control.setVisible(true);
    control.setBounds(row);
    area.removeFromTop(16);
  };
  if (inspectorTab == 3)
  {
    field(notesLabel, notesEditor, 120);
    field(colourLabel, colourBar, 28);
    return;
  }
  if (inspectorTab == 2)
  {
    outputLabel.setText(cuedeck::u8s(u8"Enviar esta cue para"), juce::dontSendNotification);
    place(outputLabel, 24);
    area.removeFromTop(10);
    for (int i = 0; i < sendButtons.size(); ++i)
    {
      auto row = area.removeFromTop(46).reduced(0, 5);
      sendButtons[i]->setVisible(true);
      sendGains[i]->setVisible(true);
      sendButtons[i]->setBounds(row.removeFromLeft(juce::jmax(90, row.getWidth() / 3)));
      sendGains[i]->setBounds(row);
    }
    return;
  }
  if (inspectorTab == 1)
  {
    if (! audioRegionRelevant)
    {
      tabEmptyLabel.setText(cuedeck::u8s(u8"Esta cue não contém uma região de áudio."), juce::dontSendNotification);
      place(tabEmptyLabel, 80);
      return;
    }
    place(waveform, 104);
    area.removeFromTop(20);
    auto labels = area.removeFromTop(20);
    startLabel.setVisible(true);
    endLabel.setVisible(true);
    startLabel.setBounds(labels.removeFromLeft(labels.getWidth() / 2));
    endLabel.setBounds(labels);
    auto editors = area.removeFromTop(34);
    startEditor.setVisible(true);
    endEditor.setVisible(true);
    startEditor.setBounds(editors.removeFromLeft(editors.getWidth() / 2).withTrimmedRight(6));
    endEditor.setBounds(editors.withTrimmedLeft(6));
    place(endHintLabel, 20);
    area.removeFromTop(20);
    slider(fadeInLabel, fadeInSlider, fadeInValueLabel);
    slider(fadeLabel, fadeSlider, fadeValueLabel);
    area.removeFromTop(8);
    place(stopPreviousToggle, 28);
    area.removeFromTop(6);
    place(editAudioButton, 30);
    area.removeFromTop(4);
    place(analyseAudioButton, 30);
    area.removeFromTop(4);
    place(cueEqBypassToggle, 28);
    area.removeFromTop(10);
    place(rehearsalLabel, 20);
    place(rehearsalCombo, 28);
    area.removeFromTop(4);
    place(addRehearsalButton, 28);
    area.removeFromTop(4);
    place(rehearseFromButton, 28);
    return;
  }
  place(nameLabel, 20);
  auto name = area.removeFromTop(34);
  numberEditor.setVisible(true);
  nameEditor.setVisible(true);
  numberEditor.setBounds(name.removeFromLeft(54));
  name.removeFromLeft(8);
  nameEditor.setBounds(name);
  area.removeFromTop(10);
  place(enabledToggle, 28);
  area.removeFromTop(12);
  if (showPathEditor) field(mediaLabel, mediaPathEditor);
  else
  {
    place(mediaLabel, 24);
    if (audioRegionRelevant) { area.removeFromTop(8); place(waveform, 96); }
    area.removeFromTop(18);
  }
  if (showWait) field(durationLabel, durationEditor);
  if (showTypeHint) { place(typeHintLabel, 36); area.removeFromTop(8); }
  if (audioRegionRelevant || current->type.equalsIgnoreCase("Fade"))
    slider(gainLabel, gainSlider, gainValueLabel);
  if (audioRegionRelevant) { place(loopToggle, 28); area.removeFromTop(14); }
  field(transitionLabel, transitionCombo);
  if (! showGroup) return;
  if (showGroupMode)
  {
    field(groupModeLabel, groupModeCombo);
    if (groupModeCombo.getSelectedId() == 3) place(groupModeWarnLabel, 24);
  }
  place(membersLabel, 24);
  if (memberRows.isEmpty()) place(emptyMembersLabel, 24);
  for (auto* row : memberRows) place(*row, 30);
  place(candidateLabel, 24);
  place(addMemberButton, 34);
}

void CueInspector::setCue(const cuedeck::persistence::CueDefinition* cue)
{
  if (cue != nullptr && (! current || current->id != cue->id))
    if (auto* viewport = findParentComponentOfClass<juce::Viewport>()) viewport->setViewPosition(0, 0);
  if (! juce::Component::isMouseButtonDownAnywhere())
    sliderHeld = false;

  if (cue != nullptr && current.has_value() && current->id == cue->id)
  {
    // O refresh chega no callback e no timer. Não repor sliders a meio do
    // arrasto, nem o texto de início/fim enquanto o editor tem o foco.
    if (dragInProgress())
      return;

    const bool sameCore = current->mediaPath == cue->mediaPath
                       && current->name == cue->name
                       && current->number == cue->number
                       && std::abs(current->durationSec - cue->durationSec) < kSecondsMatch
                       && std::abs(current->gainDb - cue->gainDb) < 0.05
                       && std::abs(current->fadeSec - cue->fadeSec) < 0.05
                       && std::abs(current->fadeInSec - cue->fadeInSec) < kSecondsMatch
                       && std::abs(current->fadeOutSec - cue->fadeOutSec) < kSecondsMatch
                       && std::abs(current->startSec - cue->startSec) < kSecondsMatch
                       && std::abs(current->endSec - cue->endSec) < kSecondsMatch
                       && current->loop == cue->loop
                       && current->transition == cue->transition
                       && current->childCueIds == cue->childCueIds
                       && current->groupMode == cue->groupMode
                       && current->colourHex.equalsIgnoreCase(cue->colourHex)
                       && current->notes == cue->notes
                       && sameSends(current->busSends, cue->busSends);
    const bool nameStable = nameEditor.hasKeyboardFocus(true)
                         || nameEditor.getText() == cue->name;
    const bool numberStable = numberEditor.hasKeyboardFocus(true)
                           || numberEditor.getText() == cue->number;
    const bool notesStable = notesEditor.hasKeyboardFocus(true)
                          || notesEditor.getText() == cue->notes;
    const bool pathStable = ! isPathEditableType(cue->type)
                         || mediaPathEditor.hasKeyboardFocus(true)
                         || mediaPathEditor.getText() == cue->mediaPath;
    const bool startStable = startEditor.hasKeyboardFocus(true)
                          || std::abs(parseSeconds(startEditor.getText()) - cue->startSec) < kSecondsMatch;
    const bool endStable = endEditor.hasKeyboardFocus(true)
                        || std::abs(parseSeconds(endEditor.getText()) - cue->endSec) < kSecondsMatch;
    if (sameCore && nameStable && numberStable && notesStable && pathStable && startStable && endStable)
      return;
  }

  if (cue == nullptr)
  {
    if (numberEditor.hasKeyboardFocus(true))
      commitCueNumber();
    if (nameEditor.hasKeyboardFocus(true))
      commitCueName();
    if (notesEditor.hasKeyboardFocus(true))
      commitCueNotes();
    if (mediaPathEditor.hasKeyboardFocus(true))
      commitMediaPath();
    if (startEditor.hasKeyboardFocus(true) || endEditor.hasKeyboardFocus(true))
      emitRegion();

    current.reset();
    cueMetaLabel.setText("Nenhum cue seleccionado", juce::dontSendNotification);
    mediaLabel.setText(cuedeck::u8s(u8"Ficheiro: —"), juce::dontSendNotification);
    waveform.setMedia({}, 0.0, 0.0, false);
    showWait = false;
    showPathEditor = false;
    showTypeHint = false;
    audioRegionRelevant = true;
    typeHintLabel.setText({}, juce::dontSendNotification);
    syncControlsFromCue();
    rebuildGroupMembers();
    resized();
    if (! numberEditor.hasKeyboardFocus(true))
      numberEditor.setText({}, juce::dontSendNotification);
    if (! nameEditor.hasKeyboardFocus(true))
      nameEditor.setText({}, juce::dontSendNotification);
    if (! notesEditor.hasKeyboardFocus(true))
      notesEditor.setText({}, juce::dontSendNotification);
    if (! mediaPathEditor.hasKeyboardFocus(true))
      mediaPathEditor.setText({}, juce::dontSendNotification);
    return;
  }

  const bool sameId = current.has_value() && current->id == cue->id;
  if (current.has_value() && ! sameId
      && (startEditor.hasKeyboardFocus(true) || endEditor.hasKeyboardFocus(true)))
    emitRegion();

  const bool editingName = sameId && nameEditor.hasKeyboardFocus(true);
  const bool editingNumber = sameId && numberEditor.hasKeyboardFocus(true);
  const bool editingNotes = sameId && notesEditor.hasKeyboardFocus(true);
  const bool editingPath = sameId && mediaPathEditor.hasKeyboardFocus(true);
  const bool keepStart = sameId && startEditor.hasKeyboardFocus(true);
  const bool keepEnd = sameId && endEditor.hasKeyboardFocus(true);
  const bool keepDuration = sameId && durationEditor.hasKeyboardFocus(true);

  current = *cue;
  cueMetaLabel.setText(cue->name, juce::dontSendNotification);
  if (! editingNumber)
    numberEditor.setText(cue->number, juce::dontSendNotification);
  if (! editingName)
    nameEditor.setText(cue->name, juce::dontSendNotification);
  if (! editingNotes)
    notesEditor.setText(cue->notes, juce::dontSendNotification);
  showPathEditor = isPathEditableType(cue->type);
  if (showPathEditor)
  {
    mediaLabel.setText(cuedeck::u8s(u8"Parâmetro (mediaPath)"), juce::dontSendNotification);
    if (! editingPath)
      mediaPathEditor.setText(cue->mediaPath, juce::dontSendNotification);
  }
  else
  {
    mediaLabel.setText("Ficheiro: " + juce::File(cue->mediaPath).getFileName(),
                       juce::dontSendNotification);
  }
  headerLabel.setText(cuedeck::u8s(u8"Inspetor da cue  ·  Cue ") + cue->number, juce::dontSendNotification);
  const bool listWithoutFile = isChildListType(cue->type) && cue->mediaPath.isEmpty();
  const bool hideWave = listWithoutFile || showPathEditor;
  waveform.setMedia(hideWave ? juce::String() : cue->mediaPath,
                    cue->startSec, cue->endSec, ! hideWave);
  showWait = cue->type.trim().equalsIgnoreCase("Wait");
  {
    const auto t = cue->type.trim();
    showTypeHint = false;
    audioRegionRelevant = true;
    juce::String hint;
    if (t.equalsIgnoreCase("Stop") || t.equalsIgnoreCase("Pause") || t.equalsIgnoreCase("Resume"))
    {
      showTypeHint = true;
      audioRegionRelevant = false;
      hint = cuedeck::u8s(u8"Transporte All: actua em todas as vozes (não é stop/pause por cue).");
    }
    else if (t.equalsIgnoreCase("OscSend"))
    {
      showTypeHint = true;
      audioRegionRelevant = false;
      hint = cuedeck::u8s(u8"OSC ainda não implementado — o GO avança sem enviar rede.");
    }
    else if (t.equalsIgnoreCase("Snapshot"))
    {
      showTypeHint = true;
      audioRegionRelevant = false;
      hint = cuedeck::u8s(u8"Snapshot: só gains de bus neste marco (sem plugins).");
    }
    else if (t.equalsIgnoreCase("MidiSend"))
    {
      showTypeHint = true;
      audioRegionRelevant = false;
      hint = cuedeck::u8s(u8"MidiSend: mediaPath note/cc/pc/… — sem SysEx arbitrário.");
    }
    else if (t.equalsIgnoreCase("Timecode"))
    {
      showTypeHint = true;
      audioRegionRelevant = false;
      hint = cuedeck::u8s(u8"Timecode: posiciona o TC interno (sem LTC OUT de hardware).");
    }
    else if (t.equalsIgnoreCase("Fade"))
    {
      showTypeHint = true;
      audioRegionRelevant = false;
      hint = cuedeck::u8s(u8"Fade: rampa linear por bloco no bus indicado (precisa de busSends).");
    }
    else if (t.equalsIgnoreCase("Marker") || t.equalsIgnoreCase("Wait") || isChildListType(t))
    {
      audioRegionRelevant = false;
    }
    typeHintLabel.setText(hint, juce::dontSendNotification);
  }
  syncControlsFromCue(keepStart, keepEnd, keepDuration, editingPath, editingNotes);
  rebuildGroupMembers();
  resized();
}

void CueInspector::setCatalogue(const std::vector<cuedeck::persistence::CueDefinition>& cues)
{
  catalogue = cues;
  for (auto* row : memberRows)
    row->title.setText(memberLabel(row->childId), juce::dontSendNotification);
}

void CueInspector::setCandidateMember(const juce::String& cueId, const juce::String& label)
{
  candidateId = cueId;
  candidateText = label;

  const bool inGroup = current.has_value()
                    && isChildListType(current->type)
                    && cueId.isNotEmpty()
                    && cueId != current->id;
  bool already = false;
  if (inGroup)
    for (const auto& id : current->childCueIds)
      if (id == cueId)
        already = true;

  addMemberButton.setEnabled(inGroup && ! already);
  if (label.isNotEmpty())
    candidateLabel.setText(cuedeck::u8s(u8"A adicionar: ") + label, juce::dontSendNotification);
  else
    candidateLabel.setText(cuedeck::u8s(u8"Seleccione outra cue antes do grupo."),
                           juce::dontSendNotification);
}

juce::String CueInspector::memberLabel(const juce::String& childId) const
{
  for (const auto& cue : catalogue)
  {
    if (cue.id != childId)
      continue;
    if (cue.number.isNotEmpty())
      return cue.number + "  " + cue.name;
    return cue.name;
  }
  return childId;
}

int CueInspector::groupBlockHeight() const
{
  if (! showGroup)
    return 0;

  int height = kGapM + kLabelH + 4;
  if (showGroupMode)
  {
    height += kLabelH + kComboH + kGapM;
    if (groupModeCombo.getSelectedId() == 3)
      height += 4 + kStemsWarnH;
  }
  if (memberRows.isEmpty())
    height += kLabelH + 4;
  else
    height += memberRows.size() * (kMemberRowH + 2);
  height += kHintH + 4 + kAddMemberH;
  return height;
}

void CueInspector::publishGroupChildren(std::vector<juce::String> childIds)
{
  if (! current.has_value() || ! onGroupChildrenChanged)
    return;
  onGroupChildrenChanged(current->id, childIds);
}

void CueInspector::rebuildGroupMembers()
{
  for (auto* row : memberRows)
  {
    row->removeButton.onClick = nullptr;
    row->upButton.onClick = nullptr;
    row->downButton.onClick = nullptr;
  }
  memberRows.clear();

  showGroup = current.has_value() && isChildListType(current->type);
  showGroupMode = showGroup && current->type.trim().equalsIgnoreCase("Group");
  if (! showGroup)
  {
    addMemberButton.setEnabled(false);
    return;
  }

  if (showGroupMode)
  {
    groupModeCombo.setSelectedId(groupModeItemId(current->groupMode),
                                 juce::dontSendNotification);
  }

  const bool playlist = current->type.trim().equalsIgnoreCase("Playlist");
  membersLabel.setText(playlist ? cuedeck::u8s(u8"Membros da playlist")
                                : cuedeck::u8s(u8"Membros"),
                       juce::dontSendNotification);
  addMemberButton.setButtonText(playlist
                                   ? cuedeck::u8s(u8"Adicionar cue seleccionada à playlist")
                                   : cuedeck::u8s(u8"Adicionar cue seleccionada ao grupo"));

  const int count = (int) current->childCueIds.size();
  for (int i = 0; i < count; ++i)
  {
    const auto childId = current->childCueIds[(size_t) i];
    auto* row = memberRows.add(new MemberRow());
    row->childId = childId;
    row->title.setText(memberLabel(childId), juce::dontSendNotification);
    row->upButton.setEnabled(i > 0);
    row->downButton.setEnabled(i + 1 < count);
    row->upButton.onClick = [this, i]
    {
      if (! current.has_value() || i <= 0)
        return;
      auto ids = current->childCueIds;
      std::swap(ids[(size_t) i], ids[(size_t) (i - 1)]);
      publishGroupChildren(std::move(ids));
    };
    row->downButton.onClick = [this, i]
    {
      if (! current.has_value() || i + 1 >= (int) current->childCueIds.size())
        return;
      auto ids = current->childCueIds;
      std::swap(ids[(size_t) i], ids[(size_t) (i + 1)]);
      publishGroupChildren(std::move(ids));
    };
    row->removeButton.onClick = [this, childId]
    {
      if (! current.has_value())
        return;
      std::vector<juce::String> ids;
      ids.reserve(current->childCueIds.size());
      for (const auto& id : current->childCueIds)
        if (id != childId)
          ids.push_back(id);
      publishGroupChildren(std::move(ids));
    };
    addAndMakeVisible(row);
  }

  setCandidateMember(candidateId, candidateText);
}

void CueInspector::setOutputBuses(const std::vector<cuedeck::persistence::BusDefinition>& buses)
{
  bool same = buses.size() == outputBuses.size();
  for (size_t i = 0; same && i < buses.size(); ++i)
    same = buses[i].id == outputBuses[i].id && buses[i].name == outputBuses[i].name;
  if (same) return;
  outputBuses = buses;
  sendButtons.clear();
  sendGains.clear();
  for (const auto& bus : outputBuses)
  {
    auto* toggle = sendButtons.add(new juce::ToggleButton(bus.name));
    toggle->setTooltip(bus.name);
    toggle->setColour(juce::ToggleButton::textColourId, tokens::text);
    toggle->onClick = [this] { commitSends(); };
    addAndMakeVisible(toggle);
    auto* gain = sendGains.add(new juce::Slider());
    gain->setSliderStyle(juce::Slider::LinearHorizontal);
    gain->setTextBoxStyle(juce::Slider::TextBoxRight, false, 70, 24);
    gain->setRange(-60.0, 12.0, 0.1);
    gain->setTextValueSuffix(" dB");
    gain->setColour(juce::Slider::trackColourId, tokens::accent);
    gain->setColour(juce::Slider::thumbColourId, tokens::text);
    gain->setTooltip(cuedeck::u8s(u8"Nível deste envio (aplica-se já se a cue estiver a tocar)"));
    gain->onDragStart = [this] { sliderHeld = true; };
    gain->onDragEnd = [this] { sliderHeld = false; };
    gain->onValueChange = [this] { commitSends(); };
    addAndMakeVisible(gain);
  }
  syncSends();
  resized();
}

void CueInspector::syncSends()
{
  for (int i = 0; i < sendButtons.size(); ++i)
  {
    bool enabled = false;
    double gain = 0.0;
    if (current.has_value())
    {
      if (current->busSends.empty() && outputBuses[(size_t) i].id == "bus.pa") enabled = true;
      for (const auto& send : current->busSends)
        if (send.busId == outputBuses[(size_t) i].id) { enabled = true; gain = send.gainDb; }
    }
    sendButtons[i]->setToggleState(enabled, juce::dontSendNotification);
    sendButtons[i]->setEnabled(! showLocked && current.has_value()
                               && (audioRegionRelevant || current->type.equalsIgnoreCase("Fade")));
    sendGains[i]->setEnabled(sendButtons[i]->isEnabled() && enabled);
    if (! sendGains[i]->isMouseButtonDown()) sendGains[i]->setValue(gain, juce::dontSendNotification);
  }
}

void CueInspector::commitSends()
{
  if (showLocked || suppressNotify || ! current.has_value() || ! onSendsChanged) return;
  std::vector<cuedeck::persistence::BusSend> sends;
  for (int i = 0; i < sendButtons.size(); ++i)
    if (sendButtons[i]->getToggleState())
      sends.push_back({ outputBuses[(size_t) i].id, sendGains[i]->getValue() });
  if (sends.empty()) { syncSends(); return; }
  current->busSends = sends;
  const auto id = current->id;
  onSendsChanged(id, sends);
  syncSends();
}

void CueInspector::emitDuration()
{
  if (suppressNotify || ! current.has_value() || ! onDurationChanged)
    return;
  if (! current->type.trim().equalsIgnoreCase("Wait"))
    return;

  const double durationSec = parseSeconds(durationEditor.getText());
  if (std::abs(current->durationSec - durationSec) < kSecondsMatch)
    return;
  onDurationChanged(current->id, durationSec);
}

void CueInspector::emitGainFade()
{
  if (suppressNotify || ! current.has_value())
    return;
  if (onGainFadeChanged)
    onGainFadeChanged(current->id, gainSlider.getValue(), fadeSlider.getValue());
}

void CueInspector::emitRegion()
{
  if (suppressNotify || emittingRegion || ! current.has_value() || ! onRegionChanged)
    return;

  const auto cueId = current->id;
  const double startSec = parseSeconds(startEditor.getText());
  const double endSec = parseSeconds(endEditor.getText());
  const double fadeInSec = juce::jmax(0.0, fadeInSlider.getValue());
  const double fadeOutSec = juce::jmax(0.0, fadeSlider.getValue());
  const bool loop = loopToggle.getToggleState();
  const auto transition = transitionKey();
  const int shownTransition = transitionCombo.getSelectedId();
  const bool sameTransition = transitionToId(current->transition) == shownTransition
                           && (shownTransition != 99 || transitionCombo.getText() == current->transition);
  const bool unchanged = std::abs(current->startSec - startSec) < kSecondsMatch
                      && std::abs(current->endSec - endSec) < kSecondsMatch
                      && std::abs(current->fadeInSec - fadeInSec) < kFadeMatch
                      && std::abs(displayedFadeOut(*current) - fadeOutSec) < kFadeMatch
                      && current->loop == loop
                      && sameTransition;
  if (unchanged)
    return;

  {
    FlagGuard guard(emittingRegion);
    onRegionChanged(cueId, startSec, endSec, fadeInSec, fadeOutSec, loop, transition);
  }

  if (current.has_value() && current->id == cueId)
  {
    current->startSec = startSec;
    current->endSec = endSec;
    current->fadeInSec = fadeInSec;
    current->fadeOutSec = fadeOutSec;
    current->fadeSec = fadeOutSec;
    current->loop = loop;
    current->transition = transition;
  }
}

void CueInspector::commitCueName()
{
  if (suppressNotify || ! current.has_value() || ! onNameChanged)
    return;

  // Cópias locais: o callback pode voltar a entrar em setCue e substituir `current`.
  const auto cueId = current->id;
  const auto newName = nameEditor.getText();
  onNameChanged(cueId, newName);
}

void CueInspector::commitCueNumber()
{
  if (suppressNotify || ! current.has_value() || ! onNumberChanged)
    return;

  const auto cueId = current->id;
  const auto newNumber = numberEditor.getText().trim();
  if (newNumber.isEmpty())
  {
    numberEditor.setText(current->number, juce::dontSendNotification);
    return;
  }
  onNumberChanged(cueId, newNumber);
}

void CueInspector::commitMediaPath()
{
  if (suppressNotify || ! current.has_value() || ! onMediaPathChanged || ! showPathEditor)
    return;

  const auto cueId = current->id;
  onMediaPathChanged(cueId, mediaPathEditor.getText().trim());
}

void CueInspector::commitCueNotes()
{
  if (suppressNotify || ! current.has_value() || ! onNotesChanged)
    return;

  const auto cueId = current->id;
  onNotesChanged(cueId, notesEditor.getText());
}

void CueInspector::syncControlsFromCue(bool keepStartText, bool keepEndText, bool keepDurationText,
                                       bool keepMediaPathText, bool keepNotesText)
{
  suppressNotify = true;

  auto showSeconds = [](juce::TextEditor& editor, const juce::String& text, bool keep)
  {
    if (keep || editor.getText() == text)
      return;
    editor.setText(text, juce::dontSendNotification);
  };

  if (! current.has_value())
  {
    gainSlider.setValue(0.0, juce::dontSendNotification);
    fadeInSlider.setValue(0.0, juce::dontSendNotification);
    fadeSlider.setValue(0.0, juce::dontSendNotification);
    gainValueLabel.setText("0.0 dB", juce::dontSendNotification);
    fadeInValueLabel.setText("0.0 s", juce::dontSendNotification);
    fadeValueLabel.setText("0.0 s", juce::dontSendNotification);
    showSeconds(startEditor, {}, keepStartText);
    showSeconds(endEditor, {}, keepEndText);
    showSeconds(durationEditor, {}, keepDurationText);
    if (! keepMediaPathText)
      mediaPathEditor.setText({}, juce::dontSendNotification);
    if (! keepNotesText)
      notesEditor.setText({}, juce::dontSendNotification);
    durationEditor.setEnabled(false);
    loopToggle.setToggleState(false, juce::dontSendNotification);
    stopPreviousToggle.setToggleState(false, juce::dontSendNotification);
    enabledToggle.setToggleState(true, juce::dontSendNotification);
    showTransition("Manual");
    sendsLabel.setText(formatSends({}), juce::dontSendNotification);
    transitionCombo.setEnabled(false);
    gainSlider.setEnabled(false);
    fadeInSlider.setEnabled(false);
    fadeSlider.setEnabled(false);
    loopToggle.setEnabled(false);
    stopPreviousToggle.setEnabled(false);
    enabledToggle.setEnabled(false);
    nameEditor.setEnabled(false);
    notesEditor.setEnabled(false);
    colourBar.setEnabledBar(false);
    startEditor.setEnabled(false);
    endEditor.setEnabled(false);
    suppressNotify = false;
    return;
  }

  const bool audioOk = audioRegionRelevant;
  const bool isFade = current->type.trim().equalsIgnoreCase("Fade");
  // Fade usa ganho alvo + duração de rampa; não usa região de clip.
  gainSlider.setEnabled(audioOk || isFade);
  fadeInSlider.setEnabled(audioOk);
  fadeSlider.setEnabled(audioOk || isFade);
  outputLabel.setText(cuedeck::u8s(u8"Saídas da cue"), juce::dontSendNotification);
  transitionCombo.setEnabled(true);
  loopToggle.setEnabled(audioOk);
  stopPreviousToggle.setEnabled(audioOk);
  enabledToggle.setEnabled(true);
  nameEditor.setEnabled(true);
  notesEditor.setEnabled(true);
  if (! keepNotesText && notesEditor.getText() != current->notes)
    notesEditor.setText(current->notes, juce::dontSendNotification);
  colourBar.setEnabledBar(true);
  colourBar.setSelectedHex(current->colourHex);
  startEditor.setEnabled(audioOk);
  endEditor.setEnabled(audioOk);
  durationEditor.setEnabled(showWait);

  const double fadeOut = displayedFadeOut(*current);
  gainSlider.setValue(current->gainDb, juce::dontSendNotification);
  fadeInSlider.setValue(current->fadeInSec, juce::dontSendNotification);
  fadeSlider.setValue(fadeOut, juce::dontSendNotification);
  gainValueLabel.setText(juce::String(current->gainDb, 1) + " dB", juce::dontSendNotification);
  fadeInValueLabel.setText(juce::String(current->fadeInSec, 1) + " s", juce::dontSendNotification);
  fadeValueLabel.setText(juce::String(fadeOut, 1) + " s", juce::dontSendNotification);
  showSeconds(startEditor, formatSeconds(current->startSec), keepStartText);
  showSeconds(endEditor, formatSeconds(current->endSec), keepEndText);
  showSeconds(durationEditor, formatSeconds(current->durationSec), keepDurationText);
  if (! keepMediaPathText && mediaPathEditor.getText() != current->mediaPath)
    mediaPathEditor.setText(current->mediaPath, juce::dontSendNotification);
  loopToggle.setToggleState(current->loop, juce::dontSendNotification);
  stopPreviousToggle.setToggleState(current->stopPreviousOnGo, juce::dontSendNotification);
  enabledToggle.setToggleState(current->enabled, juce::dontSendNotification);
  {
    bool allBypass = ! current->pluginChain.plugins.empty();
    for (const auto& p : current->pluginChain.plugins)
      if (p.enabled)
        allBypass = false;
    cueEqBypassToggle.setToggleState(allBypass && ! current->pluginChain.plugins.empty(),
                                     juce::dontSendNotification);
  }
  rehearsalCombo.clear(juce::dontSendNotification);
  int markId = 1;
  for (const auto& m : current->rehearsalMarks)
  {
    const auto label = (m.name.isNotEmpty() ? m.name : juce::String("Marca"))
                       + " @ " + juce::String(m.timeSec, 3) + " s";
    rehearsalCombo.addItem(label, markId++);
  }
  if (rehearsalCombo.getNumItems() > 0)
    rehearsalCombo.setSelectedItemIndex(0, juce::dontSendNotification);
  showTransition(current->transition);
  syncSends();
  sendsLabel.setText(cuedeck::u8s(u8"Selecione as saídas e ajuste o nível de cada envio."), juce::dontSendNotification);


  suppressNotify = false;
}

void CueInspector::showTransition(const juce::String& key)
{
  const int id = transitionToId(key);
  transitionCombo.clear(juce::dontSendNotification);
  transitionCombo.addItem("Manual", 1);
  transitionCombo.addItem("Auto-continua", 2);
  transitionCombo.addItem("Auto-segue", 3);
  if (id == 99)
    transitionCombo.addItem(key, 99);
  transitionCombo.setSelectedId(id, juce::dontSendNotification);
}

juce::String CueInspector::transitionKey() const
{
  switch (transitionCombo.getSelectedId())
  {
    case 2: return "AutoContinue";
    case 3: return "AutoFollow";
    case 99: return transitionCombo.getText();
    default: return "Manual";
  }
}

bool CueInspector::dragInProgress() const
{
  if (sliderHeld
      || gainSlider.isMouseButtonDown()
      || fadeSlider.isMouseButtonDown()
      || fadeInSlider.isMouseButtonDown())
    return true;
  for (auto* gain : sendGains)
    if (gain != nullptr && gain->isMouseButtonDown())
      return true;
  return false;
}

juce::String CueInspector::formatDuration(double sec)
{
  sec = juce::jmax(0.0, sec);
  const int totalTenths = (int) std::llround(sec * 10.0);
  const int mins = totalTenths / 600;
  const int secs = (totalTenths / 10) % 60;
  const int tenths = totalTenths % 10;
  return juce::String::formatted("%02d:%02d.%d", mins, secs, tenths);
}

juce::String CueInspector::busIdToLabel(const juce::String& busId)
{
  auto id = busId.fromLastOccurrenceOf(".", false, false).toUpperCase();
  return id.isNotEmpty() ? id : busId.toUpperCase();
}
}
