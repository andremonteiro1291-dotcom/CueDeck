#include "devices/DeviceEndpointRegistry.h"

#include <cstdlib>
#include <iostream>

int main()
{
  auto reg = cuedeck::devices::DeviceEndpointRegistry::makeDualInterfacePrototype();
  if (reg.list().size() != 2)
  {
    std::cerr << "Esperava 2 interfaces no protótipo\n";
    return EXIT_FAILURE;
  }

  cuedeck::devices::DeviceEndpoint out;
  std::string error;
  if (! reg.resolve("dev.interface.a", out, error))
  {
    std::cerr << error << "\n";
    return EXIT_FAILURE;
  }

  if (reg.resolve("dev.missing", out, error))
  {
    std::cerr << "Não deve haver fallback silencioso para endpoint em falta\n";
    return EXIT_FAILURE;
  }
  if (error.find("sem fallback") == std::string::npos)
  {
    std::cerr << "Mensagem de erro sem menção a fallback: " << error << "\n";
    return EXIT_FAILURE;
  }

  // Endpoint presente mas indisponível
  reg.clear();
  reg.addEndpoint({ "dev.down", "Down", "WASAPI", false, 2 });
  if (reg.resolve("dev.down", out, error))
  {
    std::cerr << "Endpoint indisponível não pode resolver\n";
    return EXIT_FAILURE;
  }

  std::cout << "devices_no_silent_fallback_ok\n";
  return EXIT_SUCCESS;
}
