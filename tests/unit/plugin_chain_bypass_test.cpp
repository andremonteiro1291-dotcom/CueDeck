#include "audio/PluginChain.h"

#include <iostream>

/** Host insert chain: accepts bypass (enabled) + IComponent stateXml without a real VST3
    module; getPluginStateXml fails honestly without an IComponent instance. */
int main()
{
  cuedeck::audio::PluginChain chain;
  chain.addPlugin("C:/does-not-exist.vst3", "Fake", false, "estado-ignorado");
  if (chain.size() != 1)
  {
    std::cerr << "addPlugin não registrou o insert VST3\n";
    return 1;
  }

  juce::String state;
  if (chain.getPluginStateXml(0, state))
  {
    std::cerr << "getPluginStateXml não deveria ter sucesso sem instância\n";
    return 2;
  }

  juce::String error;
  if (chain.showPluginEditor(0, error))
  {
    std::cerr << "showPluginEditor não deveria ter sucesso sem prepare\n";
    return 3;
  }
  if (error.isEmpty())
  {
    std::cerr << "Era esperada uma mensagem de erro\n";
    return 4;
  }

  // prepareToPlay deve falhar (ficheiro inexistente) sem deixar a cadeia prepared.
  if (chain.prepareToPlay(48000.0, 256))
  {
    std::cerr << "prepareToPlay não deveria ter sucesso com VST inexistente\n";
    return 5;
  }
  if (chain.isPrepared())
  {
    std::cerr << "Cadeia não deveria ficar prepared após falha\n";
    return 6;
  }

  std::cout << "plugin_chain_bypass_test ok\n";
  return 0;
}
