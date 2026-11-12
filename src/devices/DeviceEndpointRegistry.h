#pragma once

#include <optional>
#include <string>
#include <vector>

namespace cuedeck::devices
{
struct DeviceEndpoint
{
  std::string id;
  std::string name;
  std::string backend; // WASAPI | ASIO | Simulated
  bool available = false;
  int maxOutputChannels = 0;
};

class DeviceEndpointRegistry
{
public:
  void clear();
  void addEndpoint(DeviceEndpoint endpoint);

  const DeviceEndpoint* find(const std::string& id) const;
  std::vector<DeviceEndpoint> list() const { return endpoints; }

  /**
   * Resolve routing. Nunca faz fallback silencioso para outro device
   * se o endpoint pedido estiver em falta ou indisponível.
   */
  bool resolve(const std::string& endpointId,
               DeviceEndpoint& out,
               std::string& error) const;

  /** Protótipo M0: duas interfaces lógicas (simulação). */
  static DeviceEndpointRegistry makeDualInterfacePrototype();

private:
  std::vector<DeviceEndpoint> endpoints;
};
}
