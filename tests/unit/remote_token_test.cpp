#include "remote/RemoteControlApi.h"

#include <iostream>

int main()
{
  using cuedeck::remote::RemoteControlApi;
  using cuedeck::remote::HttpRequest;

  const auto token = RemoteControlApi::generateAccessToken();
  if (token.length() != 32)
  {
    std::cerr << "token length esperado 32, obtido " << token.length() << "\n";
    return 1;
  }

  const auto path = RemoteControlApi::publicPathForToken(token);
  if (! path.startsWith("/r/") || ! path.endsWith("/"))
  {
    std::cerr << "publicPathForToken inválido: " << path << "\n";
    return 1;
  }

  if (RemoteControlApi::stripTokenPrefix("/", token).has_value()
      || RemoteControlApi::stripTokenPrefix("/r/wrong/", token).has_value()
      || RemoteControlApi::stripTokenPrefix("/api/state", token).has_value())
  {
    std::cerr << "stripTokenPrefix aceitou path sem token válido\n";
    return 1;
  }

  const auto root = RemoteControlApi::stripTokenPrefix("/r/" + token + "/", token);
  const auto state = RemoteControlApi::stripTokenPrefix("/r/" + token + "/api/state", token);
  if (! root.has_value() || root->isNotEmpty()
      || ! state.has_value() || *state != "api/state")
  {
    std::cerr << "stripTokenPrefix falhou para paths válidos\n";
    return 1;
  }

  RemoteControlApi api;
  api.setAccessToken(token);

  HttpRequest bad;
  bad.method = "GET";
  bad.path = "/";
  const auto denied = api.handle(bad);
  if (denied.statusCode != 404
      || ! denied.contentType.contains("text/html")
      || ! denied.body.contains("QDec")
      || ! denied.body.contains(juce::String::fromUTF8(
            u8"Não é possível aceder, tens que pedir ao administrador acesso.")))
  {
    std::cerr << "GET / sem token deveria servir HTML 404 com mensagem QDec\n";
    return 1;
  }

  HttpRequest ok;
  ok.method = "GET";
  ok.path = "/r/" + token + "/";
  if (api.handle(ok).statusCode != 200
      || ! api.handle(ok).contentType.contains("text/html"))
  {
    std::cerr << "GET /r/token/ deveria servir HTML\n";
    return 1;
  }

  // Token diferente → 404
  HttpRequest other;
  other.method = "GET";
  other.path = "/r/" + RemoteControlApi::generateAccessToken() + "/";
  if (api.handle(other).statusCode != 404
      || ! api.handle(other).body.contains("QDec"))
  {
    std::cerr << "token errado deveria ser HTML 404\n";
    return 1;
  }

  std::cout << "remote_token_ok\n";
  return 0;
}
