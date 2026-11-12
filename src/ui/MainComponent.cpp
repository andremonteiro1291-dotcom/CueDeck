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
  titleLabel.setFont(juce::FontOptions(28.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(titleLabel);

  projectLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(projectLabel);

  statusLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(statusLabel);

  nextCueLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(nextCueLabel);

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

  addAndMakeVisible(goButton);
  addAndMakeVisible(pauseButton);
  addAndMakeVisible(stopButton);
  addAndMakeVisible(panicButton);
  addAndMakeVisible(playDemoButton);
  addAndMakeVisible(saveButton);
  addAndMakeVisible(loadButton);

  setSize(1100, 700);
  refreshStatus();
}

MainComponent::~MainComponent()
{
  audioEngine.shutdown();
}

void MainComponent::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
  g.setColour(tokens::panel);
  g.fillRoundedRectangle(getLocalBounds().reduced(16).toFloat(), 10.0f);
  g.setColour(tokens::border);
  g.drawRoundedRectangle(getLocalBounds().reduced(16).toFloat(), 10.0f, 1.0f);
}

void MainComponent::resized()
{
  auto area = getLocalBounds().reduced(32);
  titleLabel.setBounds(area.removeFromTop(40));
  projectLabel.setBounds(area.removeFromTop(28));
  statusLabel.setBounds(area.removeFromTop(28));
  nextCueLabel.setBounds(area.removeFromTop(28));
  area.removeFromTop(16);

  auto row = area.removeFromTop(56);
  goButton.setBounds(row.removeFromLeft(140));
  row.removeFromLeft(12);
  pauseButton.setBounds(row.removeFromLeft(100));
  row.removeFromLeft(8);
  stopButton.setBounds(row.removeFromLeft(100));
  row.removeFromLeft(8);
  panicButton.setBounds(row.removeFromLeft(120));

  area.removeFromTop(16);
  auto tools = area.removeFromTop(40);
  playDemoButton.setBounds(tools.removeFromLeft(160));
  tools.removeFromLeft(8);
  saveButton.setBounds(tools.removeFromLeft(160));
  tools.removeFromLeft(8);
  loadButton.setBounds(tools.removeFromLeft(160));
}

void MainComponent::refreshStatus()
{
  const auto& p = projectStore.getProject();
  projectLabel.setText("Projecto: " + p.name + "  |  Guardado: "
                         + juce::String(projectStore.isDirty() ? "alterações por guardar" : "sim"),
                       juce::dontSendNotification);

  statusLabel.setText("Motor: " + juce::String(p.sampleRate) + " Hz  |  Vozes activas: "
                        + juce::String(audioEngine.activeVoiceCount())
                        + " / " + juce::String(audioEngine.maxVoices())
                        + "  |  Device: " + audioEngine.deviceStatus(),
                      juce::dontSendNotification);

  const auto* next = scheduler.selectedCue();
  nextCueLabel.setText(next != nullptr
                         ? ("PRÓXIMA CUE: " + next->number + " — " + next->name)
                         : "PRÓXIMA CUE: (nenhuma)",
                       juce::dontSendNotification);
}

void MainComponent::onGo()
{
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
  statusLabel.setText("Projecto guardado em " + demoProjectPath.getFullPathName(),
                      juce::dontSendNotification);
}

void MainComponent::onLoad()
{
  juce::String error;
  if (! projectStore.loadFromFile(demoProjectPath, error))
  {
    statusLabel.setText("Erro ao reabrir: " + error, juce::dontSendNotification);
    return;
  }

  // Contrato: LoadProject não inicia reprodução.
  audioEngine.stopAllImmediate();
  scheduler.setCues(projectStore.getProject().cues);
  audioEngine.setBuses(projectStore.getProject().buses);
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

  juce::String error;
  if (! audioEngine.playFile(demoWavPath, "bus.pa", error))
  {
    statusLabel.setText("Falha de reprodução: " + error, juce::dontSendNotification);
    return;
  }
  refreshStatus();
}
}
