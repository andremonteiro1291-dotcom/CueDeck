#include "ui/DebugTraceWindow.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"
#include "diagnostics/DebugTrace.h"
#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
namespace
{
// Consola escura (REAPER ShowConsoleMsg / Carla Logs / grandMA2 Message Center).
const juce::Colour kConsoleBg { 0xff0b0e12 };
const juce::Colour kConsoleText { 0xffd8dee9 };
}

/**
 * Painel pequeno, sob pedido (Ajuda > Debug / F12).
 * Referências de UX:
 * - REAPER: janela opcional, texto mono selecionável, Clear/Close, Copiar.
 * - grandMA2 Message Center: histórico cronológico + categorias + export.
 * - Carla Logs: falhas de plugin em linguagem natural.
 * - JUCE AudioPluginHost: "Show Debug Log" no menu, não permanente.
 * Formato de linha (estilo rtk.log / REAPER): HH:MM:SS  [Categoria]  frase
 */
class DebugTraceWindow::Content final : public juce::Component,
                                        private juce::ChangeListener
{
public:
  Content()
  {
    logEditor.setMultiLine(true, true);
    logEditor.setReadOnly(true);
    logEditor.setCaretVisible(true);
    logEditor.setScrollbarsShown(true);
    logEditor.setPopupMenuEnabled(true);
    logEditor.setFont(juce::FontOptions(12.0f).withName("Consolas"));
    logEditor.setColour(juce::TextEditor::backgroundColourId, kConsoleBg);
    logEditor.setColour(juce::TextEditor::textColourId, kConsoleText);
    logEditor.setColour(juce::TextEditor::outlineColourId, tokens::border);
    logEditor.setColour(juce::TextEditor::highlightColourId, juce::Colour(0xff3b4f6b));
    logEditor.setColour(juce::TextEditor::focusedOutlineColourId, tokens::accent);
    addAndMakeVisible(logEditor);

    legend.setText(cuedeck::u8s(u8"UI · AudioEngine · PluginChain · VST3 · Media · Projeto · System"),
                   juce::dontSendNotification);
    legend.setColour(juce::Label::textColourId, tokens::textSecondary);
    legend.setFont(juce::FontOptions(10.5f));
    addAndMakeVisible(legend);

    copyButton.onClick = [this]
    {
      juce::SystemClipboard::copyTextToClipboard(logEditor.getText());
      cuedeck::diagnostics::DebugTrace::log(
        cuedeck::diagnostics::DebugCategory::System,
        cuedeck::u8s(u8"Histórico copiado para a área de transferência."));
    };
    exportButton.setButtonText(cuedeck::u8s(u8"Exportar…"));
    exportButton.onClick = []
    {
      auto chooser = std::make_shared<juce::FileChooser>(
        cuedeck::u8s(u8"Exportar consola de debug"),
        cuedeck::app::AppPaths::documentsRoot().getChildFile("cuedeck-debug-console.txt"),
        "*.txt");
      chooser->launchAsync(juce::FileBrowserComponent::saveMode
                             | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::warnAboutOverwriting,
                           [chooser](const juce::FileChooser& fc)
                           {
                             const auto file = fc.getResult();
                             if (file == juce::File())
                               return;
                             juce::String error;
                             if (! cuedeck::diagnostics::DebugTrace::instance().exportToFile(file, error))
                               juce::AlertWindow::showMessageBoxAsync(
                                 juce::AlertWindow::WarningIcon,
                                 cuedeck::u8s(u8"Exportação"),
                                 error.isNotEmpty() ? error
                                                    : cuedeck::u8s(u8"Falha ao exportar."));
                             else
                               cuedeck::diagnostics::DebugTrace::log(
                                 cuedeck::diagnostics::DebugCategory::System,
                                 cuedeck::u8s(u8"Histórico exportado para ") + file.getFullPathName());
                           });
    };
    clearButton.onClick = []
    {
      cuedeck::diagnostics::DebugTrace::instance().clear();
      cuedeck::diagnostics::DebugTrace::log(
        cuedeck::diagnostics::DebugCategory::System,
        cuedeck::u8s(u8"Histórico limpo."));
    };
    closeButton.onClick = [this]
    {
      if (onRequestClose)
        onRequestClose();
    };

    addAndMakeVisible(copyButton);
    addAndMakeVisible(exportButton);
    addAndMakeVisible(clearButton);
    addAndMakeVisible(closeButton);

    cuedeck::diagnostics::DebugTrace::instance().addChangeListener(this);
    refreshText();
  }

  ~Content() override
  {
    cuedeck::diagnostics::DebugTrace::instance().removeChangeListener(this);
  }

  std::function<void()> onRequestClose;

  void resized() override
  {
    auto area = getLocalBounds().reduced(6);
    auto bottom = area.removeFromBottom(26);
    legend.setBounds(area.removeFromBottom(16));
    area.removeFromBottom(2);
    logEditor.setBounds(area);
    copyButton.setBounds(bottom.removeFromLeft(68).reduced(1));
    exportButton.setBounds(bottom.removeFromLeft(88).reduced(1));
    clearButton.setBounds(bottom.removeFromLeft(68).reduced(1));
    closeButton.setBounds(bottom.removeFromRight(68).reduced(1));
  }

  void changeListenerCallback(juce::ChangeBroadcaster*) override { refreshText(); }

private:
  void refreshText()
  {
    const auto text = cuedeck::diagnostics::DebugTrace::instance().formatAll();
    const bool stickToEnd = ! logEditor.hasKeyboardFocus(true)
                            || logEditor.getHighlightedRegion().isEmpty();
    logEditor.setText(text, false);
    if (stickToEnd)
      logEditor.moveCaretToEnd();
  }

  juce::TextEditor logEditor;
  juce::Label legend;
  juce::TextButton copyButton { "Copiar" };
  juce::TextButton exportButton;
  juce::TextButton clearButton { "Limpar" };
  juce::TextButton closeButton { "Fechar" };
};

DebugTraceWindow::DebugTraceWindow()
  : DocumentWindow("Debug",
                   kConsoleBg,
                   DocumentWindow::closeButton)
{
  setUsingNativeTitleBar(true);
  auto* body = new Content();
  body->onRequestClose = [this] { closeButtonPressed(); };
  setContentOwned(body, true);
  setResizable(true, false);
  setResizeLimits(340, 180, 1000, 700);
  // Painel compacto (não ocupa o ecrã como uma dock permanente).
  centreWithSize(460, 260);
  setVisible(true);
  toFront(true);

  cuedeck::diagnostics::DebugTrace::log(
    cuedeck::diagnostics::DebugCategory::System,
    cuedeck::u8s(u8"Painel Debug aberto."));
}

DebugTraceWindow::~DebugTraceWindow()
{
  clearContentComponent();
}

void DebugTraceWindow::closeButtonPressed()
{
  setVisible(false);
}
}
