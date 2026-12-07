#include "ui/views/StartupWelcomePanel.h"

#include "app/Localization.h"
#include "app/Utf8.h"
#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
juce::Font StartupWelcomePanel::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

StartupWelcomePanel::StartupWelcomePanel()
{
  using namespace tokens;

  brandLabel.setText("CueDeck", juce::dontSendNotification);
  brandLabel.setFont(segoe(28.0f, juce::Font::bold));
  brandLabel.setColour(juce::Label::textColourId, accent);
  brandLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(brandLabel);

  titleLabel.setText(cuedeck::u8s(u8"Bem-vindo"), juce::dontSendNotification);
  titleLabel.setFont(segoe(20.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  titleLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(titleLabel);

  subtitleLabel.setFont(segoe(14.0f));
  subtitleLabel.setColour(juce::Label::textColourId, textSecondary);
  subtitleLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(subtitleLabel);

  recentCaption.setFont(segoe(12.0f, juce::Font::bold));
  recentCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(recentCaption);

  recentBox.setColour(juce::ComboBox::backgroundColourId, surface);
  recentBox.setColour(juce::ComboBox::textColourId, text);
  addAndMakeVisible(recentBox);

  auto stylePrimary = [](juce::TextButton& b, bool accentFill)
  {
    using namespace tokens;
    b.setColour(juce::TextButton::buttonColourId, accentFill ? accent : surface);
    b.setColour(juce::TextButton::textColourOffId, accentFill ? background : text);
  };

  openRecentButton.onClick = [this]
  {
    const int id = recentBox.getSelectedId();
    if (id <= 0 || id > recentPaths.size() || ! onOpenRecent)
      return;
    onOpenRecent(juce::File(recentPaths[id - 1]));
  };
  stylePrimary(openRecentButton, false);
  addAndMakeVisible(openRecentButton);

  openOtherButton.onClick = [this]
  {
    if (onOpenOtherProject)
      onOpenOtherProject();
  };
  openOtherButton.setTooltip(cuedeck::u8s(u8"Escolher um ficheiro .cuedeck (ou .json legado)"));
  stylePrimary(openOtherButton, true);
  addAndMakeVisible(openOtherButton);

  newBlankButton.onClick = [this]
  {
    if (onNewBlankProject)
      onNewBlankProject();
  };
  newBlankButton.setTooltip(cuedeck::u8s(u8"Projecto vazio só com buses — depois Guardar projecto ou com biblioteca"));
  stylePrimary(newBlankButton, false);
  addAndMakeVisible(newBlankButton);

  templateButton.onClick = [this]
  {
    if (onOpenTemplate)
      onOpenTemplate();
  };
  templateButton.setTooltip(cuedeck::u8s(u8"Modelo demo com cues e media de exemplo (sem autoplay)"));
  stylePrimary(templateButton, false);
  addAndMakeVisible(templateButton);

  footerNote.setFont(segoe(11.0f));
  footerNote.setColour(juce::Label::textColourId, textSecondary);
  footerNote.setJustificationType(juce::Justification::centred);
  retranslate();
  addAndMakeVisible(footerNote);

  setRecentProjects({});
}

void StartupWelcomePanel::retranslate()
{
  titleLabel.setText(cuedeck::tr("welcome.title", u8"Bem-vindo"), juce::dontSendNotification);
  subtitleLabel.setText(cuedeck::tr("welcome.subtitle", u8"Como pretende começar esta sessão?"),
                        juce::dontSendNotification);
  recentCaption.setText(cuedeck::tr("welcome.recent_caption", u8"Projectos recentes nesta máquina"),
                        juce::dontSendNotification);
  openRecentButton.setButtonText(cuedeck::tr("welcome.open_recent", u8"Abrir recente"));
  openOtherButton.setButtonText(cuedeck::tr("welcome.open_other", u8"Abrir outro projecto…"));
  newBlankButton.setButtonText(cuedeck::tr("welcome.new_blank", u8"Novo projecto"));
  templateButton.setButtonText(cuedeck::tr("welcome.template", u8"Modelo (demo)"));
  footerNote.setText(cuedeck::tr("welcome.footer",
                                 u8"Pode mudar o idioma depois em Configurações → Geral."),
                     juce::dontSendNotification);
}

void StartupWelcomePanel::setRecentProjects(const juce::StringArray& absolutePaths)
{
  recentPaths = absolutePaths;
  recentBox.clear(juce::dontSendNotification);
  int id = 1;
  for (const auto& path : recentPaths)
    recentBox.addItem(juce::File(path).getFileName() + cuedeck::u8s(u8" — ") + path, id++);
  if (recentPaths.isEmpty())
  {
    recentBox.addItem(cuedeck::u8s(u8"(nenhum projecto recente)"), 1);
    openRecentButton.setEnabled(false);
  }
  else
  {
    openRecentButton.setEnabled(true);
    recentBox.setSelectedId(1, juce::dontSendNotification);
  }
}

void StartupWelcomePanel::paint(juce::Graphics& g)
{
  using namespace tokens;
  g.fillAll(background.withAlpha(0.92f));

  auto card = getLocalBounds().toFloat().withSizeKeepingCentre(520.0f, 460.0f);
  g.setColour(panel);
  g.fillRoundedRectangle(card, 14.0f);
  g.setColour(border);
  g.drawRoundedRectangle(card, 14.0f, 1.2f);
  g.setColour(accent.withAlpha(0.35f));
  g.fillRect(card.getX(), card.getY(), card.getWidth(), 4.0f);
}

void StartupWelcomePanel::resized()
{
  auto card = getLocalBounds().withSizeKeepingCentre(520, 460).reduced(28);
  brandLabel.setBounds(card.removeFromTop(34));
  card.removeFromTop(4);
  titleLabel.setBounds(card.removeFromTop(28));
  card.removeFromTop(4);
  subtitleLabel.setBounds(card.removeFromTop(24));
  card.removeFromTop(18);

  recentCaption.setBounds(card.removeFromTop(20));
  card.removeFromTop(4);
  recentBox.setBounds(card.removeFromTop(32));
  card.removeFromTop(8);
  openRecentButton.setBounds(card.removeFromTop(36));
  card.removeFromTop(14);

  openOtherButton.setBounds(card.removeFromTop(40));
  card.removeFromTop(10);
  newBlankButton.setBounds(card.removeFromTop(36));
  card.removeFromTop(8);
  templateButton.setBounds(card.removeFromTop(36));
  card.removeFromTop(16);
  footerNote.setBounds(card.removeFromTop(36));
}
}
