#include "diagnostics/DebugTrace.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

namespace cuedeck::diagnostics
{
DebugTrace& DebugTrace::instance()
{
  static DebugTrace* t = new DebugTrace();
  return *t;
}

juce::String DebugTrace::categoryLabel(DebugCategory category)
{
  switch (category)
  {
    case DebugCategory::UI: return "UI";
    case DebugCategory::AudioEngine: return "AudioEngine";
    case DebugCategory::PluginChain: return "PluginChain";
    case DebugCategory::VST3: return "VST3";
    case DebugCategory::Media: return "Media";
    case DebugCategory::Projeto: return "Projeto";
    case DebugCategory::System: return "System";
  }
  return "System";
}

juce::Colour DebugTrace::categoryColour(DebugCategory category)
{
  // Paleta tipo consola: categorias distintas, fundo escuro.
  switch (category)
  {
    case DebugCategory::UI: return juce::Colour(0xff7ec8e3);          // azul claro
    case DebugCategory::AudioEngine: return juce::Colour(0xfff0c674); // âmbar
    case DebugCategory::PluginChain: return juce::Colour(0xffb5bd68); // verde-lima
    case DebugCategory::VST3: return juce::Colour(0xffde935f);        // laranja
    case DebugCategory::Media: return juce::Colour(0xff8abeb7);       // teal
    case DebugCategory::Projeto: return juce::Colour(0xffc5a3e0);     // lilás
    case DebugCategory::System: return juce::Colour(0xffc5c8c6);      // cinza
  }
  return juce::Colours::lightgrey;
}

void DebugTrace::log(DebugCategory category, const juce::String& naturalLanguageMessage)
{
  instance().append(category, naturalLanguageMessage);
}

void DebugTrace::append(DebugCategory category, const juce::String& message)
{
  DebugEvent event;
  event.millisSinceEpoch = juce::Time::currentTimeMillis();
  event.category = category;
  event.message = message;

  {
    const juce::ScopedLock sl(lock);
    events.push_back(std::move(event));
    while (events.size() > kMaxEvents)
      events.pop_front();
  }

  // Espelho em ficheiro (padrão Bitwig engine.log / host log) — pasta criada sob pedido.
  {
    const auto file = cuedeck::app::AppPaths::logsDirectory().getChildFile("debug_console.log");
    const auto t = juce::Time(event.millisSinceEpoch);
    const auto line = juce::String::formatted("%02d:%02d:%02d",
                                              t.getHours(), t.getMinutes(), t.getSeconds())
                      + "  [" + categoryLabel(category) + "]  " + message + "\n";
    file.appendText(line, false, false);
  }

  if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
  {
    if (mm->isThisTheMessageThread())
      sendChangeMessage();
    else
      juce::MessageManager::callAsync([this] { sendChangeMessage(); });
  }
}

void DebugTrace::clear()
{
  {
    const juce::ScopedLock sl(lock);
    events.clear();
  }
  sendChangeMessage();
}

std::vector<DebugEvent> DebugTrace::snapshot() const
{
  const juce::ScopedLock sl(lock);
  return { events.begin(), events.end() };
}

juce::String DebugTrace::formatAll() const
{
  // Formato tipo REAPER rtk.log / grandMA2 feedback: HH:MM:SS  [Cat]  frase
  juce::String out;
  for (const auto& e : snapshot())
  {
    const auto t = juce::Time(e.millisSinceEpoch);
    out << juce::String::formatted("%02d:%02d:%02d",
                                   t.getHours(), t.getMinutes(), t.getSeconds())
        << "  [" << categoryLabel(e.category) << "]  "
        << e.message << "\n";
  }
  return out;
}

bool DebugTrace::exportToFile(const juce::File& file, juce::String& error) const
{
  error.clear();
  if (file == juce::File())
  {
    error = cuedeck::u8s(u8"Caminho de exportação inválido.");
    return false;
  }
  const auto parent = file.getParentDirectory();
  if (! parent.isDirectory() && ! parent.createDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar a pasta de destino.");
    return false;
  }
  if (! file.replaceWithText(formatAll()))
  {
    error = cuedeck::u8s(u8"Não foi possível escrever o ficheiro de debug.");
    return false;
  }
  return true;
}
}
