#include "remote/RemoteControlApi.h"

#include <iostream>

int main()
{
  using cuedeck::remote::RemoteControlApi;
  using cuedeck::remote::HttpRequest;
  using cuedeck::remote::RemoteStateSnapshot;
  using cuedeck::remote::RemoteCatalogPage;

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
  const auto ui = api.handle(ok);
  if (ui.statusCode != 200
      || ! ui.contentType.contains("text/html")
      || ! ui.body.contains("remote.css")
      || ! ui.body.contains("remote.js"))
  {
    std::cerr << "GET /r/token/ deveria servir HTML com assets relativos\n";
    return 1;
  }

  HttpRequest css;
  css.method = "GET";
  css.path = "/r/" + token + "/remote.css";
  const auto cssRes = api.handle(css);
  if (cssRes.statusCode != 200
      || ! cssRes.contentType.contains("text/css")
      || ! cssRes.body.contains("--accent")
      || ! cssRes.body.contains("#0B0F15"))
  {
    std::cerr << "GET remote.css falhou\n";
    return 1;
  }

  HttpRequest js;
  js.method = "GET";
  js.path = "/r/" + token + "/remote.js";
  const auto jsRes = api.handle(js);
  if (jsRes.statusCode != 200
      || ! jsRes.contentType.contains("javascript")
      || ! jsRes.body.contains("api/state")
      || ! jsRes.body.contains("prepare_cue"))
  {
    std::cerr << "GET remote.js falhou\n";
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

  api.setStateProvider([]()
  {
    RemoteStateSnapshot snap;
    snap.sessionId = "sess-test";
    snap.projectName = "Wonderland";
    snap.mode = "espetaculo";
    snap.standby.id = "cue-1";
    snap.standby.number = "014";
    snap.standby.name = "Entrada";
    snap.standby.eligible = true;
    snap.standby.transition = "Manual";
    snap.standby.durationSec = 162.0;
    return snap;
  });

  HttpRequest stateReq;
  stateReq.method = "GET";
  stateReq.path = "/r/" + token + "/api/state";
  const auto stateRes = api.handle(stateReq);
  if (stateRes.statusCode != 200
      || ! stateRes.body.contains("protocolVersion")
      || ! stateRes.body.contains("sess-test")
      || ! stateRes.body.contains("Wonderland"))
  {
    std::cerr << "api/state enriquecido falhou\n";
    return 1;
  }

  api.setCatalogProvider([](int offset, int limit)
  {
    RemoteCatalogPage page;
    page.catalogRevision = 3;
    page.offset = offset;
    page.limit = limit;
    page.total = 1;
    auto* o = new juce::DynamicObject();
    o->setProperty("id", "cue-1");
    o->setProperty("number", "014");
    o->setProperty("name", "Entrada");
    page.cues.add(juce::var(o));
    return page;
  });

  HttpRequest cuesReq;
  cuesReq.method = "GET";
  cuesReq.path = "/r/" + token + "/api/cues";
  cuesReq.query = "offset=0&limit=50";
  const auto cuesRes = api.handle(cuesReq);
  if (cuesRes.statusCode != 200 || ! cuesRes.body.contains("catalogRevision"))
  {
    std::cerr << "api/cues falhou\n";
    return 1;
  }

  int goCount = 0;
  api.setCommandHandler([&](const juce::String& command, const juce::var&)
  {
    if (command == "go")
      ++goCount;
    return juce::String();
  });

  HttpRequest cmd;
  cmd.method = "POST";
  cmd.path = "/r/" + token + "/api/command";
  cmd.body = R"({"command":"go","commandId":"abc-1"})";
  if (api.handle(cmd).statusCode != 200 || goCount != 1)
  {
    std::cerr << "comando go falhou\n";
    return 1;
  }
  // Dedupe
  if (api.handle(cmd).statusCode != 200 || goCount != 1)
  {
    std::cerr << "dedupe de commandId falhou\n";
    return 1;
  }

  HttpRequest badGain;
  badGain.method = "POST";
  badGain.path = "/r/" + token + "/api/command";
  badGain.body = R"({"command":"set_gain","busId":"bus.pa","gainDb":999})";
  if (api.handle(badGain).statusCode != 400)
  {
    std::cerr << "set_gain fora de limites deveria ser 400\n";
    return 1;
  }

  HttpRequest nanGain;
  nanGain.method = "POST";
  nanGain.path = "/r/" + token + "/api/command";
  nanGain.body = R"({"command":"set_gain","busId":"bus.pa","gainDb":"nope"})";
  if (api.handle(nanGain).statusCode != 400)
  {
    std::cerr << "set_gain string deveria ser 400\n";
    return 1;
  }

  std::cout << "remote_token_ok\n";
  return 0;
}
