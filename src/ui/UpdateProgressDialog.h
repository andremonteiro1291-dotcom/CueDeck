#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace cuedeck::ui
{
/**
 * Diálogo modal bloqueante para descarga de atualização.
 * Mostra versão de destino destacada + notas da release GitHub,
 * barra de progresso e Cancelar. Sempre no topo.
 */
class UpdateProgressDialog final : public juce::DialogWindow
{
public:
  /**
   * @param progressValue 0..1 actualizado durante a descarga
   * @param targetVersion versão de destino (ex. 0.9.1 ou v0.9.1)
   * @param releaseBody corpo Markdown da GitHub Release (notes)
   * @param onCancelRequested cancelar descarga
   */
  UpdateProgressDialog(double& progressValue,
                       const juce::String& targetVersion,
                       const juce::String& releaseBody,
                       std::function<void()> onCancelRequested);
  ~UpdateProgressDialog() override;

  void setStatusText(const juce::String& text);
  void closeButtonPressed() override;
  void showModal();

  /** Converte o body Markdown da release num texto legível (bullets). */
  static juce::String formatReleaseNotes(const juce::String& markdownBody);

private:
  class Content final : public juce::Component, private juce::Timer
  {
  public:
    Content(double& progressValue,
            const juce::String& targetVersion,
            const juce::String& releaseBody,
            std::function<void()> onCancel);
    void paint(juce::Graphics& g) override;
    void resized() override;
    void setStatusText(const juce::String& text);
    void timerCallback() override;

  private:
    double& progress;
    juce::Label heroLabel;
    juce::Label fromLabel;
    juce::Label notesHeading;
    juce::TextEditor notesEditor;
    juce::Label statusLabel;
    juce::ProgressBar bar { progress };
    juce::TextButton cancelButton;
    std::function<void()> onCancel;
  };

  Content* content = nullptr;
  std::function<void()> onCancel;
  bool closing = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UpdateProgressDialog)
};
}
