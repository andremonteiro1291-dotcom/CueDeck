#include "ui/views/PadsView.h"
#include "app/Localization.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"
#include "ui/TimeFormat.h"

#include <cmath>

namespace cuedeck::ui
{
namespace
{
juce::Colour colourFromHex(const juce::String& hex, juce::Colour fallback)
{
  auto h = hex.trim().unquoted();
  if (h.startsWithIgnoreCase("0x"))
    h = h.substring(2);
  if (h.startsWith("#"))
    h = h.substring(1);
  if (h.length() == 6)
    return juce::Colour((juce::uint32) (0xff000000u | (juce::uint32) h.getHexValue32()));
  return fallback;
}

juce::String padModeDisplayLabel(cuedeck::cues::PadMode mode)
{
  switch (mode)
  {
    case cuedeck::cues::PadMode::Restart:
      return cuedeck::tr("pads.mode.restart", u8"Reiniciar");
    case cuedeck::cues::PadMode::Overlay:
      return cuedeck::tr("pads.mode.overlay", u8"Sobrepor");
    case cuedeck::cues::PadMode::Toggle:
      return cuedeck::tr("pads.mode.toggle", u8"Tocar/parar");
    case cuedeck::cues::PadMode::WhileHeld:
      return cuedeck::tr("pads.mode.while_held", u8"Enquanto premido");
  }
  return {};
}
}

void PadsView::PageTabViewport::mouseDown(const juce::MouseEvent& e)
{
  tabDragScroll = getViewPosition();
  juce::Viewport::mouseDown(e);
}

void PadsView::PageTabViewport::mouseDrag(const juce::MouseEvent& e)
{
  if (e.mouseWasDraggedSinceMouseDown()
      && e.getDistanceFromDragStart() > 4
      && getViewedComponent() != nullptr
      && getViewedComponent()->getWidth() > getWidth())
  {
    const int maxX = getViewedComponent()->getWidth() - getWidth();
    setViewPosition(juce::jlimit(0, juce::jmax(0, maxX),
                                tabDragScroll.x - e.getDistanceFromDragStartX()),
                    0);
    return;
  }
  juce::Viewport::mouseDrag(e);
}

void PadsView::PageTabViewport::mouseWheelMove(const juce::MouseEvent& e,
                                               const juce::MouseWheelDetails& wheel)
{
  if (getViewedComponent() != nullptr && getViewedComponent()->getWidth() > getWidth())
  {
    const float delta = wheel.deltaX != 0.0f ? wheel.deltaX : wheel.deltaY;
    const int step = (int) std::lround(delta * -120.0f);
    const int maxX = getViewedComponent()->getWidth() - getWidth();
    setViewPosition(juce::jlimit(0, juce::jmax(0, maxX), getViewPositionX() + step), 0);
    return;
  }
  juce::Viewport::mouseWheelMove(e, wheel);
}

//==============================================================================
void PadsView::PadCell::setPad(const cuedeck::cues::PadDefinition& def,
                               bool playing,
                               float progress,
                               bool highlighted,
                               bool selectedForConfig,
                               bool locked)
{
  pad = def;
  isPlaying = playing;
  playProgress = progress;
  isHighlighted = highlighted;
  isConfigSelected = selectedForConfig;
  showLocked = locked;
  hasPad_ = true;
  repaint();
}

void PadsView::PadCell::paint(juce::Graphics& g)
{
  auto bounds = getLocalBounds().toFloat().reduced(2.0f);
  if (! hasPad_)
  {
    g.setColour(tokens::surface.withAlpha(0.35f));
    g.fillRoundedRectangle(bounds, 8.0f);
    return;
  }

  g.setColour(tokens::surface);
  g.fillRoundedRectangle(bounds, 8.0f);

  const auto accent = colourFromHex(pad.colourHex, tokens::accent);
  {
    juce::Path clip;
    clip.addRoundedRectangle(bounds, 8.0f);
    juce::Graphics::ScopedSaveState save(g);
    g.reduceClipRegion(clip);
    g.setColour(accent);
    g.fillRect(bounds.getX(), bounds.getY(), bounds.getWidth(), 5.0f);
  }

  if (dragOver)
  {
    g.setColour(tokens::accent.withAlpha(0.25f));
    g.fillRoundedRectangle(bounds, 8.0f);
  }

  if (isConfigSelected)
  {
    g.setColour(tokens::accent);
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.5f), 8.0f, 2.5f);
  }
  else if (isHighlighted)
  {
    g.setColour(tokens::playing);
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.5f), 8.0f, 2.0f);
  }
  else
  {
    g.setColour(tokens::border);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
  }

  auto content = getLocalBounds().reduced(10, 10);
  content.removeFromTop(2);

  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
  g.drawText(juce::String(pad.number),
             content.removeFromTop(16),
             juce::Justification::centredLeft,
             false);

  g.setColour(tokens::text);
  g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
  g.drawText(pad.name,
             content.removeFromTop(content.getHeight() - 40),
             juce::Justification::centred,
             true);

  {
    auto modeText = padModeDisplayLabel(pad.mode);
    if (pad.loop)
      modeText += cuedeck::u8s(u8" · Loop");
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(10.0f));
    g.drawText(modeText, content.removeFromTop(14), juce::Justification::centred, true);
  }

  auto footer = content;
  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(11.0f));
  g.drawText(PadsView::formatDuration(pad.durationSec),
             footer.removeFromLeft(footer.getWidth() / 2),
             juce::Justification::centredLeft,
             false);

  auto pill = footer.withSizeKeepingCentre(juce::jmin(footer.getWidth(), 78), 18).toFloat();
  g.setColour(tokens::background);
  g.fillRoundedRectangle(pill, 4.0f);
  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  g.drawText(pad.outputLabel, pill.toNearestInt(), juce::Justification::centred, true);

  if (isPlaying)
  {
    auto barBg = getLocalBounds().toFloat().reduced(6.0f, 4.0f);
    barBg = barBg.removeFromBottom(5.0f);
    g.setColour(tokens::border);
    g.fillRoundedRectangle(barBg, 2.0f);
    g.setColour(tokens::playing);
    g.fillRoundedRectangle(barBg.withWidth(barBg.getWidth() * juce::jlimit(0.0f, 1.0f, playProgress)),
                           2.0f);
  }
}

juce::String PadsView::PadCell::getTooltip()
{
  if (! hasPad_)
    return {};
  juce::String tip = cuedeck::tr("pads.tip.fire", u8"Disparar «") + pad.name
                   + cuedeck::tr("pads.tip.click", u8"» — clique; direito = menu");
  if (pad.mediaPath.isNotEmpty())
    tip << cuedeck::u8s(u8" · ") << pad.mediaPath;
  else
    tip << cuedeck::tr("pads.tip.no_media", u8" · sem media atribuída");
  tip << cuedeck::u8s(u8" · ") << padModeDisplayLabel(pad.mode);
  if (pad.loop)
    tip << cuedeck::u8s(u8" · Loop");
  return tip;
}

void PadsView::PadCell::mouseDown(const juce::MouseEvent& e)
{
  if (! hasPad_)
    return;
  if (e.mods.isPopupMenu())
  {
    showContextMenu(e.getScreenPosition());
    return;
  }
  if (onTriggered)
    onTriggered();
}

void PadsView::PadCell::mouseUp(const juce::MouseEvent& e)
{
  if (! hasPad_ || e.mods.isPopupMenu())
    return;
  if (onReleased)
    onReleased();
}

void PadsView::PadCell::showContextMenu(juce::Point<int> screenPos)
{
  if (onConfigure)
    onConfigure();

  juce::PopupMenu menu;
  menu.addItem(1, cuedeck::tr("pads.menu.configure", u8"Configurar"), true);
  menu.addSeparator();
  menu.addItem(2, cuedeck::tr("pads.menu.assign_library", u8"Atribuir da biblioteca…"), ! showLocked);
  menu.addItem(3, cuedeck::tr("pads.menu.import", u8"Importar ficheiro…"), ! showLocked);
  menu.addItem(4, cuedeck::tr("pads.menu.clear", u8"Limpar media"),
               ! showLocked && pad.mediaPath.isNotEmpty());
  menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(
                       { screenPos.x, screenPos.y, 1, 1 }),
                     [safe = juce::Component::SafePointer<PadCell>(this)](int r)
                     {
                       if (safe == nullptr || r == 0)
                         return;
                       if (r == 1 && safe->onConfigure)
                         safe->onConfigure();
                       else if (r == 2 && safe->onContextAssignLibrary)
                         safe->onContextAssignLibrary();
                       else if (r == 3 && safe->onContextImport)
                         safe->onContextImport();
                       else if (r == 4 && safe->onContextClear)
                         safe->onContextClear();
                     });
}

bool PadsView::PadCell::isInterestedInDragSource(const SourceDetails& details)
{
  return ! showLocked && hasPad_
         && details.description.toString().startsWith("cuedeck-media:");
}

void PadsView::PadCell::itemDragEnter(const SourceDetails&)
{
  dragOver = true;
  repaint();
}

void PadsView::PadCell::itemDragExit(const SourceDetails&)
{
  dragOver = false;
  repaint();
}

void PadsView::PadCell::itemDropped(const SourceDetails& details)
{
  dragOver = false;
  repaint();
  if (showLocked || ! hasPad_ || ! onDropLibraryPath)
    return;
  auto desc = details.description.toString();
  if (! desc.startsWith("cuedeck-media:"))
    return;
  onDropLibraryPath(desc.fromFirstOccurrenceOf("cuedeck-media:", false, false));
}

bool PadsView::PadCell::isInterestedInFileDrag(const juce::StringArray& files)
{
  return ! showLocked && hasPad_ && ! files.isEmpty();
}

void PadsView::PadCell::filesDropped(const juce::StringArray& files, int, int)
{
  if (showLocked || ! hasPad_ || files.isEmpty() || ! onDropExternalFile)
    return;
  onDropExternalFile(juce::File(files[0]));
}

//==============================================================================
void PadsView::NowPlayingPanel::setVoices(const std::vector<cuedeck::audio::VoiceSnapshot>& v)
{
  voices = v;
  repaint();
}

void PadsView::NowPlayingPanel::paint(juce::Graphics& g)
{
  g.fillAll(tokens::panel);

  auto area = getLocalBounds().reduced(10, 6);
  if (voices.empty())
  {
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(cuedeck::tr("pads.now_playing.empty",
                           u8"Nenhuma voz activa — disparar um pad para reproduzir"),
               area, juce::Justification::centredTop, true);
    return;
  }

  for (const auto& v : voices)
  {
    auto card = area.removeFromTop(88).toFloat();
    area.removeFromTop(8);
    g.setColour(tokens::surface);
    g.fillRoundedRectangle(card, 8.0f);
    g.setColour(tokens::border);
    g.drawRoundedRectangle(card, 8.0f, 1.0f);

    auto inner = card.reduced(10.0f, 8.0f);
    g.setColour(tokens::text);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText(v.label,
               inner.removeFromTop(20.0f).toNearestInt(),
               juce::Justification::centredLeft,
               true);

    g.setColour(v.playing ? tokens::playing : tokens::warning);
    const float cy = inner.getY() + 8.0f;
    juce::Path tri;
    tri.addTriangle(inner.getX(), cy - 5.0f, inner.getX(), cy + 5.0f, inner.getX() + 9.0f, cy);
    if (v.playing) g.fillPath(tri);
    else
    {
      g.fillRect(inner.getX(), cy - 5.0f, 3.0f, 10.0f);
      g.fillRect(inner.getX() + 6.0f, cy - 5.0f, 3.0f, 10.0f);
    }

    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(11.0f));
    const auto timeText = (v.playing ? juce::String() : cuedeck::u8s(u8"Em pausa · "))
                          + formatTime(v.positionSec) + " / " + formatTime(v.lengthSec)
                          + (v.loop ? cuedeck::u8s(u8" · Repetição")
                                    : cuedeck::u8s(u8" · Restante ")
                                        + formatTime(v.lengthSec - v.positionSec));
    g.drawText(timeText,
               (int) inner.getX() + 14, (int) inner.getY(), (int) inner.getWidth() - 14, 16,
               juce::Justification::centredLeft, true);

    inner.removeFromTop(22.0f);

    auto bar = inner.removeFromTop(6.0f);
    g.setColour(tokens::border);
    g.fillRoundedRectangle(bar, 3.0f);
    g.setColour(tokens::playing);
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * (float) juce::jlimit(0.0, 1.0, v.progress)),
                           3.0f);

    inner.removeFromTop(8.0f);
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(v.outputLabel.isNotEmpty() ? v.outputLabel : v.busId,
               inner.toNearestInt(),
               juce::Justification::centredLeft,
               true);
  }
}

juce::String PadsView::NowPlayingPanel::formatTime(double sec)
{
  return formatDurationClock(sec);
}

//==============================================================================
PadsView::PadConfigPanel::PadConfigPanel()
{
  using namespace tokens;
  titleLabel.setFont(juce::FontOptions(14.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(titleLabel);

  emptyLabel.setFont(juce::FontOptions(12.0f));
  emptyLabel.setColour(juce::Label::textColourId, textSecondary);
  emptyLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(emptyLabel);

  nameLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(nameLabel);
  nameEditor.setMultiLine(false);
  nameEditor.setFont(juce::Font(juce::FontOptions(13.0f)));
  nameEditor.onReturnKey = [this]
  {
    if (onNameChanged && current.has_value())
      onNameChanged(nameEditor.getText());
  };
  nameEditor.onFocusLost = [this]
  {
    if (onNameChanged && current.has_value() && nameEditor.getText() != current->name)
      onNameChanged(nameEditor.getText());
  };
  addAndMakeVisible(nameEditor);

  modeLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(modeLabel);
  modeCombo.addItem(padModeDisplayLabel(cuedeck::cues::PadMode::Restart), 1);
  modeCombo.addItem(padModeDisplayLabel(cuedeck::cues::PadMode::Overlay), 2);
  modeCombo.addItem(padModeDisplayLabel(cuedeck::cues::PadMode::Toggle), 3);
  modeCombo.addItem(padModeDisplayLabel(cuedeck::cues::PadMode::WhileHeld), 4);
  modeCombo.onChange = [this]
  {
    if (suppress || ! onModeChanged)
      return;
    cuedeck::cues::PadMode m = cuedeck::cues::PadMode::Restart;
    switch (modeCombo.getSelectedId())
    {
      case 2: m = cuedeck::cues::PadMode::Overlay; break;
      case 3: m = cuedeck::cues::PadMode::Toggle; break;
      case 4: m = cuedeck::cues::PadMode::WhileHeld; break;
      default: break;
    }
    onModeChanged(m);
  };
  addAndMakeVisible(modeCombo);

  loopToggle.onClick = [this]
  {
    if (! suppress && onLoopChanged)
      onLoopChanged(loopToggle.getToggleState());
  };
  addAndMakeVisible(loopToggle);

  gainLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(gainLabel);
  gainSlider.setRange(-60.0, 12.0, 0.1);
  gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  gainSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 22);
  gainSlider.setNumDecimalPlacesToDisplay(1);
  gainSlider.setTextValueSuffix(" dB");
  gainSlider.onValueChange = [this]
  {
    if (! suppress && onGainChanged)
      onGainChanged(gainSlider.getValue());
  };
  addAndMakeVisible(gainSlider);

  mediaLabel.setFont(juce::FontOptions(11.0f));
  mediaLabel.setColour(juce::Label::textColourId, textSecondary);
  mediaLabel.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(mediaLabel);

  assignLibraryButton.onClick = [this] { if (onAssignLibrary) onAssignLibrary(); };
  importButton.onClick = [this] { if (onImportFile) onImportFile(); };
  clearButton.onClick = [this] { if (onClearMedia) onClearMedia(); };
  for (auto* b : { &assignLibraryButton, &importButton, &clearButton })
  {
    b->setColour(juce::TextButton::buttonColourId, surface);
    b->setColour(juce::TextButton::textColourOffId, text);
    addAndMakeVisible(*b);
  }

  setPad(std::nullopt, false);
}

void PadsView::PadConfigPanel::setPad(const std::optional<cuedeck::cues::PadDefinition>& pad, bool locked)
{
  current = pad;
  showLocked = locked;
  syncFromPad();
}

void PadsView::PadConfigPanel::syncFromPad()
{
  using namespace tokens;
  suppress = true;
  titleLabel.setText(cuedeck::tr("pads.config.title", u8"Detalhes do pad"), juce::dontSendNotification);
  nameLabel.setText(cuedeck::tr("pads.config.name", u8"Nome"), juce::dontSendNotification);
  modeLabel.setText(cuedeck::tr("pads.config.mode", u8"Modo de disparo"), juce::dontSendNotification);
  loopToggle.setButtonText(cuedeck::tr("pads.config.loop", u8"Loop do ficheiro (one-shot desligado)"));
  gainLabel.setText(cuedeck::tr("pads.config.gain", u8"Volume (dB)"), juce::dontSendNotification);
  assignLibraryButton.setButtonText(cuedeck::tr("pads.config.assign_library", u8"Da biblioteca"));
  importButton.setButtonText(cuedeck::tr("pads.config.import", u8"Importar…"));
  clearButton.setButtonText(cuedeck::tr("pads.config.clear", u8"Limpar"));
  emptyLabel.setText(cuedeck::tr("pads.config.empty",
                                 u8"Clique direito num pad → Configurar\nou arraste media da Biblioteca."),
                     juce::dontSendNotification);

  const bool has = current.has_value();
  emptyLabel.setVisible(! has);
  nameLabel.setVisible(has);
  nameEditor.setVisible(has);
  modeLabel.setVisible(has);
  modeCombo.setVisible(has);
  loopToggle.setVisible(has);
  gainLabel.setVisible(has);
  gainSlider.setVisible(has);
  mediaLabel.setVisible(has);
  assignLibraryButton.setVisible(has);
  importButton.setVisible(has);
  clearButton.setVisible(has);

  if (has)
  {
    nameEditor.setText(current->name, juce::dontSendNotification);
    int id = 1;
    switch (current->mode)
    {
      case cuedeck::cues::PadMode::Overlay: id = 2; break;
      case cuedeck::cues::PadMode::Toggle: id = 3; break;
      case cuedeck::cues::PadMode::WhileHeld: id = 4; break;
      default: break;
    }
    modeCombo.setSelectedId(id, juce::dontSendNotification);
    loopToggle.setToggleState(current->loop, juce::dontSendNotification);
    gainSlider.setValue(current->gainDb, juce::dontSendNotification);
    mediaLabel.setText(current->mediaPath.isNotEmpty()
                         ? current->mediaPath
                         : cuedeck::tr("pads.config.no_media", u8"(sem media)"),
                       juce::dontSendNotification);
  }

  const bool canEdit = has && ! showLocked;
  nameEditor.setEnabled(canEdit);
  modeCombo.setEnabled(canEdit);
  loopToggle.setEnabled(canEdit);
  gainSlider.setEnabled(canEdit);
  assignLibraryButton.setEnabled(canEdit);
  importButton.setEnabled(canEdit);
  clearButton.setEnabled(canEdit && current.has_value() && current->mediaPath.isNotEmpty());
  suppress = false;
  resized();
}

void PadsView::PadConfigPanel::resized()
{
  auto area = getLocalBounds().reduced(8, 6);
  titleLabel.setBounds(area.removeFromTop(22));
  area.removeFromTop(4);
  if (! current.has_value())
  {
    emptyLabel.setBounds(area);
    return;
  }
  nameLabel.setBounds(area.removeFromTop(18));
  nameEditor.setBounds(area.removeFromTop(26));
  area.removeFromTop(4);
  modeLabel.setBounds(area.removeFromTop(16));
  modeCombo.setBounds(area.removeFromTop(26));
  area.removeFromTop(2);
  loopToggle.setBounds(area.removeFromTop(24));
  area.removeFromTop(2);
  gainLabel.setBounds(area.removeFromTop(16));
  gainSlider.setBounds(area.removeFromTop(26));
  area.removeFromTop(4);
  mediaLabel.setBounds(area.removeFromTop(28));
  area.removeFromTop(4);
  auto row = area.removeFromTop(28);
  const int gap = 4;
  const int w = juce::jmax(40, (row.getWidth() - gap * 2) / 3);
  assignLibraryButton.setBounds(row.removeFromLeft(w));
  row.removeFromLeft(gap);
  importButton.setBounds(row.removeFromLeft(w));
  row.removeFromLeft(gap);
  clearButton.setBounds(row);
}

//==============================================================================
void PadsView::setShowLiveHint(bool liveShow)
{
  showLocked = liveShow;
  titleLabel.setText(liveShow
                       ? cuedeck::tr("pads.title.live",
                                     u8"Pads (Espetáculo — disparo OK; media bloqueada)")
                       : cuedeck::tr("pads.title", u8"Pads de disparo tátil"),
                     juce::dontSendNotification);
  syncConfigPanel();
}

void PadsView::selectPadForConfig(int padNumber)
{
  configPadNumber = padNumber;
  syncConfigPanel();
  repaint();
}

PadsView::PadsView()
{
  using namespace tokens;

  titleLabel.setText(cuedeck::tr("pads.title", u8"Pads de disparo tátil"), juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(16.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(titleLabel);

  padsHelpLabel.setText(cuedeck::tr("pads.help",
                                    u8"Clique = disparo · abas: arrastar ←→ · Biblioteca → pad"),
                        juce::dontSendNotification);
  padsHelpLabel.setTooltip(cuedeck::tr(
      "pads.help.tip",
      u8"Arrastar as abas na horizontal muda de página. Em Espetáculo o disparo continua; media só em Ensaio."));
  padsHelpLabel.setFont(juce::FontOptions(12.0f));
  padsHelpLabel.setColour(juce::Label::textColourId, textSecondary);
  padsHelpLabel.setJustificationType(juce::Justification::centredRight);
  addAndMakeVisible(padsHelpLabel);

  tabStripViewport.setScrollBarsShown(false, false);
  // Scroll por arrastar tratado em mouseDrag (também muda de página).
  tabStripViewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
  tabStripViewport.setViewedComponent(&tabStripContent, false);
  addAndMakeVisible(tabStripViewport);
  tabStripContent.addMouseListener(this, true);
  tabStripViewport.addMouseListener(this, false);

  for (int i = 0; i < kPadCount; ++i)
  {
    pads[i].onTriggered = [this, i]
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()))
        return;
      if (onPadTriggered)
        onPadTriggered(pagePads[(size_t) i]);
    };
    pads[i].onReleased = [this, i]
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()))
        return;
      if (onPadReleased)
        onPadReleased(pagePads[(size_t) i]);
    };
    pads[i].onConfigure = [this, i]
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()))
        return;
      selectPadForConfig(pagePads[(size_t) i].number);
    };
    pads[i].onDropLibraryPath = [this, i](const juce::String& path)
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()) || ! onAssignLibraryPath)
        return;
      const auto n = pagePads[(size_t) i].number;
      selectPadForConfig(n);
      onAssignLibraryPath(n, path);
    };
    pads[i].onDropExternalFile = [this, i](const juce::File&)
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()) || ! onImportFileForPad)
        return;
      const auto n = pagePads[(size_t) i].number;
      selectPadForConfig(n);
      onImportFileForPad(n);
    };
    pads[i].onContextAssignLibrary = [this, i]
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()))
        return;
      const auto n = pagePads[(size_t) i].number;
      selectPadForConfig(n);
      if (onRequestAssignFromLibrarySelection)
        onRequestAssignFromLibrarySelection(n);
    };
    pads[i].onContextImport = [this, i]
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()) || ! onImportFileForPad)
        return;
      const auto n = pagePads[(size_t) i].number;
      selectPadForConfig(n);
      onImportFileForPad(n);
    };
    pads[i].onContextClear = [this, i]
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()) || ! onClearPadMedia)
        return;
      const auto n = pagePads[(size_t) i].number;
      selectPadForConfig(n);
      onClearPadMedia(n);
    };
    addAndMakeVisible(pads[i]);
  }

  nowPlayingHeader.setText(cuedeck::tr("pads.now_playing", u8"Em reprodução"),
                           juce::dontSendNotification);
  nowPlayingHeader.setFont(juce::FontOptions(14.0f, juce::Font::bold));
  nowPlayingHeader.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(nowPlayingHeader);
  addAndMakeVisible(nowPlaying);
  addAndMakeVisible(configPanel);

  configPanel.onModeChanged = [this](cuedeck::cues::PadMode m)
  {
    if (configPadNumber > 0 && onPadModeChanged)
      onPadModeChanged(configPadNumber, m);
  };
  configPanel.onLoopChanged = [this](bool loop)
  {
    if (configPadNumber > 0 && onPadLoopChanged)
      onPadLoopChanged(configPadNumber, loop);
  };
  configPanel.onNameChanged = [this](const juce::String& name)
  {
    if (configPadNumber > 0 && onPadNameChanged)
      onPadNameChanged(configPadNumber, name);
  };
  configPanel.onGainChanged = [this](double db)
  {
    if (configPadNumber > 0 && onPadGainChanged)
      onPadGainChanged(configPadNumber, db);
  };
  configPanel.onAssignLibrary = [this]
  {
    if (configPadNumber > 0 && onRequestAssignFromLibrarySelection)
      onRequestAssignFromLibrarySelection(configPadNumber);
  };
  configPanel.onImportFile = [this]
  {
    if (configPadNumber > 0 && onImportFileForPad)
      onImportFileForPad(configPadNumber);
  };
  configPanel.onClearMedia = [this]
  {
    if (configPadNumber > 0 && onClearPadMedia)
      onClearPadMedia(configPadNumber);
  };

  rebuildPageTabs(2, 0);
}

PadsView::~PadsView()
{
  tabStripViewport.removeMouseListener(this);
  tabStripContent.removeMouseListener(this);
  tabStripViewport.setViewedComponent(nullptr, false);
}

void PadsView::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
}

void PadsView::paintOverChildren(juce::Graphics& g)
{
  // Linha na folga do layout (nunca por baixo dos pads — paint() fica atrás dos filhos).
  g.setColour(tokens::border);
  if (separatorVertical && separatorX >= 0)
  {
    g.drawLine((float) separatorX, 8.0f,
               (float) separatorX, (float) getHeight() - 8.0f, 1.0f);
  }
  else if (! separatorVertical && separatorY >= 0)
  {
    g.drawLine(8.0f, (float) separatorY,
               (float) getWidth() - 8.0f, (float) separatorY, 1.0f);
  }
}

void PadsView::resized()
{
  auto bounds = getLocalBounds().reduced(8, 6);
  constexpr int kStackWidth = 720;
  const bool stackSide = getWidth() < kStackWidth;
  constexpr int kMinGridH = 96;

  separatorX = -1;
  separatorY = -1;
  separatorVertical = ! stackSide;

  juce::Rectangle<int> side;
  if (stackSide)
  {
    const int preferred = juce::jmin(220, juce::jmax(120, bounds.getHeight() / 4 + 32));
    const int maxSide = juce::jmax(120, bounds.getHeight() - kMinGridH - 28);
    const int sideH = juce::jlimit(120, maxSide, preferred);
    side = bounds.removeFromBottom(sideH);
    separatorY = side.getY() - 3;
    bounds.removeFromBottom(6);
  }
  else
  {
    const int sideW = juce::jlimit(180, 280, getWidth() / 3);
    side = bounds.removeFromRight(sideW);
    separatorX = side.getX() - 4;
    bounds.removeFromRight(8);
  }

  const int configH = juce::jlimit(150, stackSide ? juce::jmax(150, side.getHeight() - 48)
                                                 : juce::jmax(180, side.getHeight() * 2 / 3),
                                   juce::jmax(140, side.getHeight() * 3 / 5));
  auto configArea = side.removeFromBottom(juce::jmin(configH, side.getHeight()));
  if (side.getHeight() > 28)
  {
    side.removeFromBottom(4);
    nowPlayingHeader.setBounds(side.removeFromTop(20));
    side.removeFromTop(2);
    nowPlaying.setBounds(side);
  }
  else
  {
    nowPlayingHeader.setBounds({});
    nowPlaying.setBounds({});
  }
  configPanel.setBounds(configArea);

  titleLabel.setBounds(bounds.removeFromTop(22));
  bounds.removeFromTop(4);

  auto tabRow = bounds.removeFromTop(28);
  if (stackSide)
  {
    padsHelpLabel.setBounds(bounds.removeFromTop(18).reduced(0, 1));
    bounds.removeFromTop(2);
    tabStripViewport.setBounds(tabRow);
  }
  else
  {
    padsHelpLabel.setBounds(tabRow.removeFromRight(juce::jmin(360, tabRow.getWidth() / 2)).reduced(0, 2));
    tabRow.removeFromRight(8);
    tabStripViewport.setBounds(tabRow);
  }

  layoutTabStripContent();
  bounds.removeFromTop(6);
  layoutPadGrid(bounds);
}

void PadsView::syncConfigPanel()
{
  if (const auto* p = findPagePad(configPadNumber))
    configPanel.setPad(*p, showLocked);
  else
    configPanel.setPad(std::nullopt, showLocked);
}

const cuedeck::cues::PadDefinition* PadsView::findPagePad(int number) const
{
  for (const auto& p : pagePads)
    if (p.number == number)
      return &p;
  return nullptr;
}

void PadsView::refresh(const std::vector<cuedeck::cues::PadDefinition>& nextPads,
                       int page,
                       int pageCount,
                       const std::vector<cuedeck::audio::VoiceSnapshot>& nextVoices,
                       int highlightedPadNumber)
{
  pagePads = nextPads;
  voices = nextVoices;
  currentPage = page;
  pageCountCached = juce::jmax(1, pageCount);
  highlightedPad = highlightedPadNumber;

  rebuildPageTabs(pageCountCached, currentPage);

  for (int i = 0; i < kPadCount; ++i)
  {
    if (i < (int) pagePads.size())
    {
      const auto& p = pagePads[(size_t) i];
      const auto* voice = findVoiceForPad("pad:" + juce::String(p.number));
      const bool playing = voice != nullptr && voice->playing;
      const float progress = voice != nullptr ? (float) voice->progress : 0.0f;
      pads[i].setPad(p, playing, progress, p.number == highlightedPad,
                     p.number == configPadNumber, showLocked);
      pads[i].setVisible(true);
    }
    else
    {
      pads[i].setVisible(false);
    }
  }

  nowPlaying.setVoices(voices);
  syncConfigPanel();
  resized();
  repaint();
}

void PadsView::refresh(const cuedeck::cues::PadBank& bank,
                       const std::vector<cuedeck::audio::VoiceSnapshot>& nextVoices,
                       int highlightedPadNumber)
{
  refresh(bank.padsForCurrentPage(),
          bank.currentPage(),
          bank.pageCount(),
          nextVoices,
          highlightedPadNumber);
}

void PadsView::rebuildPageTabs(int pageCount, int page)
{
  pageCountCached = juce::jmax(1, pageCount);
  currentPage = juce::jlimit(0, pageCountCached - 1, page);

  while (pageTabs.size() > pageCountCached)
    pageTabs.removeLast();

  while (pageTabs.size() < pageCountCached)
  {
    const int index = pageTabs.size();
    auto* tab = pageTabs.add(new juce::TextButton(cuedeck::tr("pads.page", u8"Página ")
                                                  + juce::String(index + 1)));
    tab->setClickingTogglesState(true);
    tab->setRadioGroupId(0xC0DE01);
    tab->setColour(juce::TextButton::buttonColourId, tokens::surface);
    tab->setColour(juce::TextButton::buttonOnColourId, tokens::accent);
    tab->setColour(juce::TextButton::textColourOffId, tokens::textSecondary);
    tab->setColour(juce::TextButton::textColourOnId, tokens::background);
    tab->setTooltip(cuedeck::u8s(u8"Clique para abrir · arrastar na horizontal para mudar de página"));
    tab->onClick = [this, index]
    {
      if (tabSwipeNavigated)
        return;
      if (onPageChanged)
        onPageChanged(index);
    };
    tabStripContent.addAndMakeVisible(tab);
  }

  for (int i = 0; i < pageTabs.size(); ++i)
  {
    pageTabs[i]->setButtonText(cuedeck::tr("pads.page", u8"Página ") + juce::String(i + 1));
    pageTabs[i]->setToggleState(i == currentPage, juce::dontSendNotification);
  }

  layoutTabStripContent();
}

void PadsView::layoutTabStripContent()
{
  constexpr int kTabW = 88;
  constexpr int kGap = 4;
  const int n = pageTabs.size();
  const int contentW = juce::jmax(tabStripViewport.getWidth(),
                                  n > 0 ? n * kTabW + juce::jmax(0, n - 1) * kGap : 0);
  const int contentH = juce::jmax(24, tabStripViewport.getHeight());
  tabStripContent.setSize(contentW, contentH);

  int x = 0;
  for (auto* tab : pageTabs)
  {
    tab->setBounds(x, 0, kTabW, contentH);
    x += kTabW + kGap;
  }

  if (currentPage >= 0 && currentPage < pageTabs.size())
  {
    const auto r = pageTabs[currentPage]->getBounds();
    tabStripViewport.setViewPosition(juce::jmax(0, r.getCentreX() - tabStripViewport.getWidth() / 2), 0);
  }
}

void PadsView::requestPageDelta(int delta)
{
  if (delta == 0 || pageCountCached <= 1 || ! onPageChanged)
    return;
  const int next = juce::jlimit(0, pageCountCached - 1, currentPage + delta);
  if (next != currentPage)
    onPageChanged(next);
}

void PadsView::mouseDown(const juce::MouseEvent& e)
{
  auto* c = e.eventComponent;
  const bool inStrip = c == &tabStripViewport
                       || c == &tabStripContent
                       || tabStripViewport.isParentOf(c)
                       || tabStripContent.isParentOf(c);
  if (! inStrip)
  {
    tabSwipeArmed = false;
    return;
  }

  tabSwipeArmed = true;
  tabSwipeNavigated = false;
  tabSwipeStartX = e.getEventRelativeTo(&tabStripViewport).x;
  tabSwipeStartViewX = tabStripViewport.getViewPositionX();
}

void PadsView::mouseDrag(const juce::MouseEvent& e)
{
  if (! tabSwipeArmed)
    return;

  const int x = e.getEventRelativeTo(&tabStripViewport).x;
  const int dx = x - tabSwipeStartX;

  const int maxScroll = juce::jmax(0, tabStripContent.getWidth() - tabStripViewport.getWidth());
  tabStripViewport.setViewPosition(juce::jlimit(0, maxScroll, tabSwipeStartViewX - dx), 0);

  // Gesto longo → mudar de página (esquerda = seguinte, direita = anterior).
  constexpr int kPageSwipePx = 56;
  if (! tabSwipeNavigated && std::abs(dx) >= kPageSwipePx)
  {
    tabSwipeNavigated = true;
    requestPageDelta(dx < 0 ? 1 : -1);
  }
}

void PadsView::mouseUp(const juce::MouseEvent&)
{
  tabSwipeArmed = false;
}

void PadsView::layoutPadGrid(juce::Rectangle<int> area)
{
  if (area.getWidth() <= 0 || area.getHeight() <= 0)
  {
    for (auto& pad : pads)
      pad.setBounds({});
    return;
  }

  // Células encolhem com a área disponível (mínimo 1 px — nunca forçar overflow).
  const int gap = area.getWidth() < 420 ? 4 : 8;
  const int cellW = juce::jmax(1, (area.getWidth() - gap * (kCols - 1)) / kCols);
  const int cellH = juce::jmax(1, (area.getHeight() - gap * (kRows - 1)) / kRows);

  for (int row = 0; row < kRows; ++row)
  {
    for (int col = 0; col < kCols; ++col)
    {
      const int idx = row * kCols + col;
      pads[idx].setBounds(area.getX() + col * (cellW + gap),
                          area.getY() + row * (cellH + gap),
                          cellW,
                          cellH);
    }
  }
}

const cuedeck::audio::VoiceSnapshot* PadsView::findVoiceForPad(const juce::String& name) const
{
  for (const auto& v : voices)
    if (v.playing && v.cueId == name)
      return &v;
  for (const auto& v : voices)
    if (v.cueId == name)
      return &v;
  return nullptr;
}

juce::String PadsView::formatDuration(double sec)
{
  return formatDurationClock(sec);
}
}
