#include "MainComponent.h"

#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
MainComponent::MainComponent()
{
  using namespace tokens;

  demoProjectPath = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getChildFile("cuedeck_demo_project.json");
  demoWavPath = juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo/sine_440.wav");

  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  projectStore.setProject(project);
  scheduler.setCues(project.cues);
  audioEngine.prepare(project.sampleRate, 256);
  audioEngine.setBuses(project.buses);
  commands.bind(scheduler, audioEngine, projectStore);

  titleLabel.setText("CueDeck", juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(26.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(titleLabel);

  projectLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(projectLabel);
  statusLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(statusLabel);
  nextCueLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(nextCueLabel);

  cueHeaderLabel.setText("Cues — operação de espetáculo", juce::dontSendNotification);
  cueHeaderLabel.setColour(juce::Label::textColourId, accent);
  addAndMakeVisible(cueHeaderLabel);

  mixerHeaderLabel.setText("Masters", juce::dontSendNotification);
  mixerHeaderLabel.setColour(juce::Label::textColourId, accent);
  addAndMakeVisible(mixerHeaderLabel);

  cueList.setColour(juce::ListBox::backgroundColourId, panel);
  cueList.setRowHeight(36);
  addAndMakeVisible(cueList);

  auto styleButton = [](juce::TextButton& b, juce::Colour fill, juce::Colour textColour)
  {
    b.setColour(juce::TextButton::buttonColourId, fill);
    b.setColour(juce::TextButton::textColourOffId, textColour);
  };

  styleButton(goButton, playing, background);
  styleButton(pauseButton, surface, text);
  styleButton(stopButton, surface, text);
  styleButton(panicButton, danger, text);
  styleButton(playDemoButton, accent, background);
  styleButton(saveButton, surface, text);
  styleButton(loadButton, surface, text);
  styleButton(pluginButton, surface, text);

  goButton.onClick = [this] { onGo(); };
  pauseButton.onClick = [this]
  {
    commands.dispatch(cuedeck::control::Command::PauseAll);
    refreshStatus();
  };
  stopButton.onClick = [this] { onStop(); };
  panicButton.onClick = [this] { onPanic(); };
  playDemoButton.onClick = [this] { onPlayDemo(); };
  saveButton.onClick = [this] { onSave(); };
  loadButton.onClick = [this] { onLoad(); };
  pluginButton.onClick = [this] { onOpenPluginEditor(); };

  addAndMakeVisible(goButton);
  addAndMakeVisible(pauseButton);
  addAndMakeVisible(stopButton);
  addAndMakeVisible(panicButton);
  addAndMakeVisible(playDemoButton);
  addAndMakeVisible(saveButton);
  addAndMakeVisible(loadButton);
  addAndMakeVisible(pluginButton);

  rebuildMixer();
  cueList.selectRow(juce::jmax(0, scheduler.selectedIndex()));
  setSize(1280, 800);
  startTimerHz(8);
  refreshStatus();
}

MainComponent::~MainComponent()
{
  stopTimer();
  audioEngine.shutdown();
}

void MainComponent::rebuildMixer()
{
  strips.clear();
  for (const auto& bus : projectStore.getProject().buses)
  {
    auto* strip = strips.add(new MixerStrip());
    strip->busId = bus.id;
    strip->name.setText(bus.name, juce::dontSendNotification);
    strip->name.setJustificationType(juce::Justification::centred);
    strip->name.setColour(juce::Label::textColourId, tokens::text);
    addAndMakeVisible(strip->name);

    strip->fader.setSliderStyle(juce::Slider::LinearVertical);
    strip->fader.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    strip->fader.setRange(-60.0, 12.0, 0.1);
    strip->fader.setValue(bus.gainDb);
    strip->fader.onValueChange = [this, id = bus.id, slider = &strip->fader, label = &strip->value]
    {
      audioEngine.setBusGainDb(id, slider->getValue());
      label->setText(juce::String(slider->getValue(), 1) + " dB", juce::dontSendNotification);
    };
    addAndMakeVisible(strip->fader);

    strip->value.setText(juce::String(bus.gainDb, 1) + " dB", juce::dontSendNotification);
    strip->value.setJustificationType(juce::Justification::centred);
    strip->value.setColour(juce::Label::textColourId, tokens::textSecondary);
    addAndMakeVisible(strip->value);
  }
  resized();
}

void MainComponent::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
  g.setColour(tokens::panel);
  g.fillRoundedRectangle(getLocalBounds().reduced(12).toFloat(), 10.0f);
  g.setColour(tokens::border);
  g.drawRoundedRectangle(getLocalBounds().reduced(12).toFloat(), 10.0f, 1.0f);
}

void MainComponent::resized()
{
  auto area = getLocalBounds().reduced(24);
  auto header = area.removeFromTop(96);
  titleLabel.setBounds(header.removeFromTop(32));
  projectLabel.setBounds(header.removeFromTop(22));
  statusLabel.setBounds(header.removeFromTop(22));
  nextCueLabel.setBounds(header.removeFromTop(20));

  auto transport = area.removeFromBottom(72);
  goButton.setBounds(transport.removeFromLeft(140).reduced(0, 8));
  transport.removeFromLeft(8);
  pauseButton.setBounds(transport.removeFromLeft(100).reduced(0, 12));
  transport.removeFromLeft(6);
  stopButton.setBounds(transport.removeFromLeft(100).reduced(0, 12));
  transport.removeFromLeft(6);
  panicButton.setBounds(transport.removeFromLeft(120).reduced(0, 8));
  transport.removeFromLeft(16);
  playDemoButton.setBounds(transport.removeFromLeft(140).reduced(0, 14));
  transport.removeFromLeft(6);
  saveButton.setBounds(transport.removeFromLeft(100).reduced(0, 14));
  transport.removeFromLeft(6);
  loadButton.setBounds(transport.removeFromLeft(100).reduced(0, 14));
  transport.removeFromLeft(6);
  pluginButton.setBounds(transport.removeFromLeft(130).reduced(0, 14));

  auto mixerArea = area.removeFromBottom(220);
  mixerHeaderLabel.setBounds(mixerArea.removeFromTop(24));
  if (! strips.isEmpty())
  {
    const int stripW = juce::jmax(70, mixerArea.getWidth() / strips.size());
    for (auto* strip : strips)
    {
      auto col = mixerArea.removeFromLeft(stripW).reduced(8, 4);
      strip->name.setBounds(col.removeFromTop(22));
      strip->value.setBounds(col.removeFromBottom(22));
      strip->fader.setBounds(col);
    }
  }

  cueHeaderLabel.setBounds(area.removeFromTop(24));
  cueList.setBounds(area);
}

int MainComponent::getNumRows()
{
  return scheduler.cueCount();
}

void MainComponent::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
  auto bounds = juce::Rectangle<int>(0, 0, width, height).reduced(4, 2);
  g.setColour(rowIsSelected ? tokens::surface.brighter(0.1f) : tokens::surface);
  g.fillRoundedRectangle(bounds.toFloat(), 6.0f);

  if (rowIsSelected)
  {
    g.setColour(tokens::accent);
    g.drawRoundedRectangle(bounds.toFloat(), 6.0f, 2.0f);
  }

  const auto& cues = projectStore.getProject().cues;
  if (! juce::isPositiveAndBelow(rowNumber, (int) cues.size()))
    return;

  const auto& cue = cues[(size_t) rowNumber];
  g.setColour(tokens::text);
  g.setFont(juce::FontOptions(15.0f));
  g.drawText(cue.number + "  " + cue.name + "  [" + cue.type + "]  → "
               + (cue.busSends.empty() ? "PA" : cue.busSends.front().busId),
             bounds.reduced(10, 0),
             juce::Justification::centredLeft,
             true);
}

void MainComponent::listBoxItemClicked(int row, const juce::MouseEvent&)
{
  // Duplo clique não dispara som: apenas selecção (contrato).
  scheduler.selectByIndex(row);
  refreshStatus();
}

void MainComponent::selectedRowsChanged(int lastRowSelected)
{
  if (lastRowSelected >= 0)
  {
    scheduler.selectByIndex(lastRowSelected);
    refreshStatus();
  }
}

void MainComponent::timerCallback()
{
  refreshStatus();
  cueList.repaint();
}

void MainComponent::refreshStatus()
{
  const auto& p = projectStore.getProject();
  projectLabel.setText("Projecto: " + p.name + "  |  "
                         + juce::String(projectStore.isDirty() ? "Alterações por guardar" : "Guardado"),
                       juce::dontSendNotification);

  const auto probe = pluginHost.probe();
  statusLabel.setText("Motor: " + juce::String(p.sampleRate) + " Hz  |  Vozes: "
                        + juce::String(audioEngine.activeVoiceCount()) + "/"
                        + juce::String(audioEngine.maxVoices())
                        + "  |  Device: " + audioEngine.deviceStatus()
                        + "  |  VST3: " + probe.detail,
                      juce::dontSendNotification);

  const auto* next = scheduler.selectedCue();
  nextCueLabel.setText(next != nullptr
                         ? ("PRÓXIMA CUE: " + next->number + " — " + next->name)
                         : "PRÓXIMA CUE: (nenhuma)",
                       juce::dontSendNotification);

  if (scheduler.selectedIndex() >= 0)
    cueList.selectRow(scheduler.selectedIndex(), false, false);
}

void MainComponent::onGo()
{
  if (audioEngine.isPanicked())
    audioEngine.clearPanic();
  commands.dispatch(cuedeck::control::Command::Go);
  refreshStatus();
}

void MainComponent::onStop()
{
  commands.dispatch(cuedeck::control::Command::StopAll);
  refreshStatus();
}

void MainComponent::onPanic()
{
  commands.dispatch(cuedeck::control::Command::Panic);
  refreshStatus();
}

void MainComponent::onSave()
{
  juce::String error;
  if (! projectStore.saveToFile(demoProjectPath, error))
  {
    statusLabel.setText("Erro ao guardar: " + error, juce::dontSendNotification);
    return;
  }
  refreshStatus();
}

void MainComponent::onLoad()
{
  juce::String error;
  if (! projectStore.loadFromFile(demoProjectPath, error))
  {
    statusLabel.setText("Erro ao reabrir: " + error, juce::dontSendNotification);
    return;
  }

  audioEngine.stopAllImmediate();
  scheduler.setCues(projectStore.getProject().cues);
  audioEngine.setBuses(projectStore.getProject().buses);
  rebuildMixer();
  cueList.updateContent();
  refreshStatus();
  statusLabel.setText("Projecto reaberto (sem autoplay).", juce::dontSendNotification);
}

void MainComponent::onPlayDemo()
{
  if (! demoWavPath.existsAsFile())
  {
    statusLabel.setText("Fixture WAV em falta: " + demoWavPath.getFullPathName(),
                        juce::dontSendNotification);
    return;
  }

  if (audioEngine.isPanicked())
    audioEngine.clearPanic();

  juce::String error;
  if (! audioEngine.playFile(demoWavPath, "bus.pa", error))
  {
    statusLabel.setText("Falha de reprodução: " + error, juce::dontSendNotification);
    return;
  }
  refreshStatus();
}

void MainComponent::onOpenPluginEditor()
{
  juce::String error;
  juce::String detail;
  if (pluginHost.tryOpenFirstSystemVst3(detail))
  {
    statusLabel.setText(detail, juce::dontSendNotification);
    return;
  }

  if (! pluginHost.openDemoEditorWindow(error))
  {
    statusLabel.setText("Editor: " + error + " | " + detail, juce::dontSendNotification);
    return;
  }

  statusLabel.setText("Editor de prova aberto. " + detail, juce::dontSendNotification);
}
}
