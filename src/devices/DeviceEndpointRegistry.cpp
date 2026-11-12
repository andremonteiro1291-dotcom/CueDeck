#include "devices/DeviceEndpointRegistry.h"

namespace cuedeck::devices
{
void DeviceEndpointRegistry::clear()
{
  endpoints.clear();
}

void DeviceEndpointRegistry::addEndpoint(DeviceEndpoint endpoint)
{
  endpoints.push_back(std::move(endpoint));
}

const DeviceEndpoint* DeviceEndpointRegistry::find(const std::string& id) const
{
  for (const auto& e : endpoints)
    if (e.id == id)
      return &e;
  return nullptr;
}

bool DeviceEndpointRegistry::resolve(const std::string& endpointId,
                                     DeviceEndpoint& out,
                                     std::string& error) const
{
  const auto* found = find(endpointId);
  if (found == nullptr)
  {
    error = "Endpoint em falta: " + endpointId + " (sem fallback automático).";
    return false;
  }
  if (! found->available)
  {
    error = "Endpoint indisponível: " + endpointId + " (sem fallback automático).";
    return false;
  }
  out = *found;
  return true;
}

DeviceEndpointRegistry DeviceEndpointRegistry::makeDualInterfacePrototype()
{
  DeviceEndpointRegistry reg;
  reg.addEndpoint({ "dev.interface.a", "Interface A", "ASIO", true, 8 });
  reg.addEndpoint({ "dev.interface.b", "Interface B", "WASAPI", true, 4 });
  return reg;
}
}
