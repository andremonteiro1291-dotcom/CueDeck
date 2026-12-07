#include "ui/UpdateProgressDialog.h"
#include "app/UpdateService.h"
#include "app/Utf8.h"
#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
juce::String UpdateProgressDialog::formatReleaseNotes(const juce::String& markdownBody)
{
  if (markdownBody.trim().isEmpty())
    return cuedeck::u8s(u8"(Sem notas de release nesta versão.)");

  juce::StringArray out;
  for (auto line : juce::StringArray::fromLines(markdownBody))
  {
    auto t = line.trimEnd();
    // Remover headings Markdown, manter o título como secção.
    while (t.startsWith("#"))
      t = t.substring(1).trimStart();
    // Bullets comuns → marcador legível.
    if (t.startsWith("- ") || t.startsWith("* ") || t.startsWith("+ "))
      t = cuedeck::u8s(u8"• ") + t.substring(2).trimStart();
    else if (t.startsWithIgnoreCase("- [x] ") || t.startsWithIgnoreCase("- [ ] "))
      t = cuedeck::u8s(u8"• ") + t.fromFirstOccurrenceOf("] ", false, false).trimStart();

    // Strip ênfase Markdown simples.
    t = t.replace("**", "").replace("__", "").replace("`", "");

    if (t.isNotEmpty())
      out.add(t);
  }

  auto text = out.joinIntoString("\n");
  // Limitar tamanho na UI (evita janelas enormes).
  constexpr int kMaxChars = 4000;
  if (text.length() > kMaxChars)
    text = text.substring(0, kMaxChars) + cuedeck::u8s(u8"\n…");
  return text;
}

UpdateProgressDialog::Content::Content(double& progressValue,
                                       const juce::String& targetVersion,
                                       const juce::String& releaseBody,
                                       std::function<void()> onCancelIn)
  : progress(progressValue), onCancel(std::move(onCancelIn))
{
  const auto ver = targetVersion.startsWithIgnoreCase("v")
                     ? targetVersion.substring(1)
                     : targetVersion;

  heroLabel.setText(cuedeck::u8s(u8"Vai atualizar para a versão ") + ver,
                    juce::dontSendNotification);
  heroLabel.setFont(tokens::uiFont(18.0f, juce::Font::bold));
  heroLabel.setColour(juce::Label::textColourId, tokens::accent);
  heroLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(heroLabel);

  fromLabel.setText(cuedeck::u8s(u8"Versão actual: ")
                        + cuedeck::app::UpdateService::currentVersion()
                        + cuedeck::u8s(u8"  →  ") + ver,
                    juce::dontSendNotification);
  fromLabel.setFont(tokens::uiFont(12.5f));
  fromLabel.setColour(juce::Label::textColourId, tokens::textSecondary);
  fromLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(fromLabel);

  notesHeading.setText(cuedeck::u8s(u8"Novidades nesta versão"), juce::dontSendNotification);
  notesHeading.setFont(tokens::uiFont(13.0f, juce::Font::bold));
  notesHeading.setColour(juce::Label::textColourId, tokens::text);
  notesHeading.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(notesHeading);

  notesEditor.setMultiLine(true, true);
  notesEditor.setReadOnly(true);
  notesEditor.setScrollbarsShown(true);
  notesEditor.setCaretVisible(false);
  notesEditor.setPopupMenuEnabled(false);
  notesEditor.setFont(tokens::uiFont(12.5f));
  notesEditor.setColour(juce::TextEditor::backgroundColourId, tokens::panel);
  notesEditor.setColour(juce::TextEditor::textColourId, tokens::text);
  notesEditor.setColour(juce::TextEditor::outlineColourId, tokens::border);
  notesEditor.setColour(juce::TextEditor::focusedOutlineColourId, tokens::border);
  notesEditor.setText(formatReleaseNotes(releaseBody), false);
  addAndMakeVisible(notesEditor);

  statusLabel.setText(cuedeck::u8s(u8"A descarregar… 0%"), juce::dontSendNotification);
  statusLabel.setFont(tokens::uiFont(13.0f));
  statusLabel.setColour(juce::Label::textColourId, tokens::text);
  statusLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(statusLabel);

  bar.setPercentageDisplay(true);
  addAndMakeVisible(bar);

  cancelButton.setButtonText(cuedeck::u8s(u8"Cancelar"));
  cancelButton.setColour(juce::TextButton::buttonColourId, tokens::surface);
  cancelButton.setColour(juce::TextButton::textColourOffId, tokens::text);
  cancelButton.onClick = [this]
  {
    if (onCancel)
      onCancel();
  };
  addAndMakeVisible(cancelButton);

  setSize(520, 420);
  startTimerHz(10);
}

void UpdateProgressDialog::Content::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
  // Faixa subtil sob o hero.
  auto top = getLocalBounds().reduced(12).removeFromTop(64).toFloat();
  g.setColour(tokens::panel);
  g.fillRoundedRectangle(top, 8.0f);
  g.setColour(tokens::accent.withAlpha(0.35f));
  g.drawRoundedRectangle(top, 8.0f, 1.0f);
}

void UpdateProgressDialog::Content::resized()
{
  auto r = getLocalBounds().reduced(16);
  auto heroBand = r.removeFromTop(56);
  heroLabel.setBounds(heroBand.removeFromTop(28).reduced(8, 0));
  fromLabel.setBounds(heroBand.reduced(8, 0));
  r.removeFromTop(12);

  notesHeading.setBounds(r.removeFromTop(22));
  r.removeFromTop(4);

  auto footer = r.removeFromBottom(70);
  cancelButton.setBounds(footer.removeFromBottom(28).removeFromRight(120));
  footer.removeFromBottom(8);
  bar.setBounds(footer.removeFromBottom(20));
  footer.removeFromBottom(6);
  statusLabel.setBounds(footer.removeFromBottom(20));

  r.removeFromBottom(10);
  notesEditor.setBounds(r);
}

void UpdateProgressDialog::Content::setStatusText(const juce::String& text)
{
  statusLabel.setText(text, juce::dontSendNotification);
}

void UpdateProgressDialog::Content::timerCallback()
{
  bar.repaint();
}

UpdateProgressDialog::UpdateProgressDialog(double& progressValue,
                                           const juce::String& targetVersion,
                                           const juce::String& releaseBody,
                                           std::function<void()> onCancelRequested)
  : DialogWindow(cuedeck::u8s(u8"A descarregar atualização"),
                 tokens::background,
                 true,
                 true),
    onCancel(std::move(onCancelRequested))
{
  setUsingNativeTitleBar(true);
  setAlwaysOnTop(true);
  setResizable(false, false);

  content = new Content(progressValue, targetVersion, releaseBody, [this]
  {
    if (closing)
      return;
    closing = true;
    if (onCancel)
      onCancel();
    if (isCurrentlyModal())
      exitModalState(0);
    else
      setVisible(false);
  });
  setContentOwned(content, true);
  centreWithSize(content->getWidth(), content->getHeight() + getTitleBarHeight());
}

UpdateProgressDialog::~UpdateProgressDialog()
{
  if (isCurrentlyModal())
    exitModalState(0);
}

void UpdateProgressDialog::setStatusText(const juce::String& text)
{
  if (content != nullptr)
    content->setStatusText(text);
}

void UpdateProgressDialog::closeButtonPressed()
{
  if (closing)
    return;
  closing = true;
  if (onCancel)
    onCancel();
  if (isCurrentlyModal())
    exitModalState(0);
  else
    setVisible(false);
}

void UpdateProgressDialog::showModal()
{
  setVisible(true);
  toFront(true);
  enterModalState(true, nullptr, false);
}
}
