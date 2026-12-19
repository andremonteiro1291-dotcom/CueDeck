#include "remote/RemoteControlApi.h"
#include "app/Utf8.h"

#include <juce_data_structures/juce_data_structures.h>

#include <cmath>

#if __has_include("RemoteUiData.h")
 #include "RemoteUiData.h"
 #define CUEDECK_HAS_REMOTE_UI_DATA 1
#else
 #define CUEDECK_HAS_REMOTE_UI_DATA 0
#endif

namespace cuedeck::remote
{
namespace
{
HttpResponse jsonResponse(int code, const juce::var& obj)
{
  HttpResponse r;
  r.statusCode = code;
  r.contentType = "application/json; charset=utf-8";
  r.body = juce::JSON::toString(obj, false);
  return r;
}

HttpResponse textResponse(int code, const juce::String& body, const juce::String& type)
{
  HttpResponse r;
  r.statusCode = code;
  r.contentType = type;
  r.body = body;
  return r;
}

juce::String binaryToString(const char* data, int size)
{
  if (data == nullptr || size <= 0)
    return {};
  return juce::String::fromUTF8(data, size);
}

int queryInt(const juce::String& query, const juce::String& key, int fallback)
{
  auto parts = juce::StringArray::fromTokens(query, "&", "");
  for (const auto& part : parts)
  {
    if (part.startsWith(key + "="))
      return part.fromFirstOccurrenceOf("=", false, false).getIntValue();
  }
  return fallback;
}
}

void RemoteControlApi::setStateProvider(StateProvider provider)
{
  stateProvider = std::move(provider);
}

void RemoteControlApi::setCatalogProvider(CatalogProvider provider)
{
  catalogProvider = std::move(provider);
}

void RemoteControlApi::setProductionProvider(ProductionProvider provider)
{
  productionProvider = std::move(provider);
}

void RemoteControlApi::setCommandHandler(CommandHandler handler)
{
  commandHandler = std::move(handler);
}

void RemoteControlApi::setAccessToken(const juce::String& token)
{
  accessTokenValue = token.trim();
  resetCommandDedupe();
}

void RemoteControlApi::resetCommandDedupe()
{
  const juce::ScopedLock lock(dedupeLock);
  recentCommandIds.clear();
}

HttpResponse RemoteControlApi::makeDeniedPage()
{
  HttpResponse r;
  r.statusCode = 404;
  r.contentType = "text/html; charset=utf-8";
  r.body = embeddedDeniedHtml();
  return r;
}

juce::String RemoteControlApi::embeddedDeniedHtml()
{
  return cuedeck::u8s(R"HTML(<!DOCTYPE html>
<html lang="pt">
<head>
  <meta charset="utf-8"/>
  <meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover"/>
  <meta name="referrer" content="no-referrer"/>
  <title>QDec · Acesso</title>
  <style>
    :root {
      --bg: #0B0F15;
      --surface: #131A24;
      --text: #F3F6FA;
      --muted: #A2AFC2;
      --accent: #52E2D2;
      --glow: rgba(82, 226, 210, 0.35);
    }
    * { box-sizing: border-box; }
    html, body { height: 100%; }
    body {
      margin: 0;
      min-height: 100vh;
      font-family: "Segoe UI", system-ui, sans-serif;
      color: var(--text);
      background:
        radial-gradient(900px 480px at 50% -8%, #1a3048 0%, transparent 55%),
        var(--bg);
      display: grid;
      place-items: center;
      padding: 28px 20px;
    }
    .stage { position: relative; width: min(34rem, 100%); text-align: center; }
    .code {
      margin: 0;
      font-size: clamp(5.5rem, 22vw, 9.5rem);
      font-weight: 800;
      letter-spacing: -0.08em;
      line-height: 0.85;
      background: linear-gradient(180deg, #dce7f5 18%, rgba(220, 231, 245, 0.08) 92%);
      -webkit-background-clip: text;
      background-clip: text;
      color: transparent;
      user-select: none;
    }
    .card {
      margin-top: 1.25rem;
      padding: 1.35rem 1.4rem 1.5rem;
      border-radius: 16px;
      border: 1px solid #293342;
      background: color-mix(in srgb, var(--surface) 92%, transparent);
    }
    .brand {
      display: inline-block;
      margin: 0 0 0.65rem;
      font-size: 0.78rem;
      font-weight: 700;
      letter-spacing: 0.22em;
      text-transform: uppercase;
      color: var(--accent);
    }
    h1 {
      margin: 0;
      font-size: clamp(1.15rem, 3.4vw, 1.4rem);
      font-weight: 650;
      line-height: 1.45;
    }
    .hint {
      margin: 0.85rem 0 0;
      color: var(--muted);
      font-size: 0.92rem;
      line-height: 1.5;
    }
    @media (prefers-reduced-motion: reduce) {
      * { animation: none !important; }
    }
  </style>
</head>
<body>
  <div class="stage">
    <p class="code" aria-hidden="true">404</p>
    <div class="card">
      <div class="brand">QDec</div>
      <h1>Não é possível aceder, tens que pedir ao administrador acesso.</h1>
      <p class="hint">Peça ao administrador o link secreto para abrir o controlo remoto.</p>
    </div>
  </div>
</body>
</html>
)HTML");
}

juce::String RemoteControlApi::generateAccessToken()
{
  auto& rng = juce::Random::getSystemRandom();
  juce::String token;
  token.preallocateBytes(32);
  for (int i = 0; i < 32; ++i)
    token += "0123456789abcdef"[rng.nextInt(16)];
  return token;
}

juce::String RemoteControlApi::publicPathForToken(const juce::String& token)
{
  if (token.isEmpty())
    return {};
  return juce::String(kTokenPathPrefix) + token + "/";
}

std::optional<juce::String> RemoteControlApi::stripTokenPrefix(const juce::String& path,
                                                              const juce::String& expectedToken)
{
  if (expectedToken.isEmpty())
    return std::nullopt;

  const auto prefix = juce::String(kTokenPathPrefix) + expectedToken;
  if (path == prefix)
    return juce::String();
  if (path == prefix + "/")
    return juce::String();
  if (! path.startsWith(prefix + "/"))
    return std::nullopt;

  auto rest = path.substring(prefix.length() + 1);
  while (rest.startsWithChar('/'))
    rest = rest.substring(1);
  return rest;
}

HttpResponse RemoteControlApi::notFound() const
{
  return makeDeniedPage();
}

juce::String RemoteControlApi::embeddedUiCss()
{
#if CUEDECK_HAS_REMOTE_UI_DATA
  return binaryToString(cuedeck_remote_ui::remote_css, cuedeck_remote_ui::remote_cssSize);
#else
  return {};
#endif
}

juce::String RemoteControlApi::embeddedUiJs()
{
#if CUEDECK_HAS_REMOTE_UI_DATA
  return binaryToString(cuedeck_remote_ui::remote_js, cuedeck_remote_ui::remote_jsSize);
#else
  return {};
#endif
}

juce::String RemoteControlApi::embeddedUiHtml()
{
#if CUEDECK_HAS_REMOTE_UI_DATA
  const auto html = binaryToString(cuedeck_remote_ui::index_html, cuedeck_remote_ui::index_htmlSize);
  if (html.isNotEmpty())
    return html;
#endif
  // Fallback mínimo se BinaryData não estiver ligado (ex. teste isolado).
  return cuedeck::u8s(u8R"HTML(<!DOCTYPE html>
<html lang="pt-PT"><head><meta charset="utf-8"/><title>CueDeck Remoto</title>
<link rel="stylesheet" href="remote.css"/></head>
<body><p>CueDeck Remoto</p><script src="remote.js"></script></body></html>
)HTML");
}

juce::String RemoteControlApi::embeddedProductionCss()
{
#if CUEDECK_HAS_REMOTE_UI_DATA
  return binaryToString(cuedeck_remote_ui::production_css, cuedeck_remote_ui::production_cssSize);
#else
  return {};
#endif
}

juce::String RemoteControlApi::embeddedProductionJs()
{
#if CUEDECK_HAS_REMOTE_UI_DATA
  return binaryToString(cuedeck_remote_ui::production_js, cuedeck_remote_ui::production_jsSize);
#else
  return {};
#endif
}

juce::String RemoteControlApi::embeddedProductionHtml()
{
#if CUEDECK_HAS_REMOTE_UI_DATA
  const auto html = binaryToString(cuedeck_remote_ui::production_html,
                                   cuedeck_remote_ui::production_htmlSize);
  if (html.isNotEmpty())
    return html;
#endif
  return cuedeck::u8s(u8R"HTML(<!DOCTYPE html>
<html lang="pt-PT"><head><meta charset="utf-8"/><title>CueDeck Produção</title>
<link rel="stylesheet" href="production.css"/></head>
<body><p>CueDeck Produção</p><script src="production.js"></script></body></html>
)HTML");
}

HttpResponse RemoteControlApi::handleAsset(const juce::String& restLower) const
{
  if (restLower == "remote.css")
  {
    const auto css = embeddedUiCss();
    if (css.isEmpty())
      return notFound();
    return textResponse(200, css, "text/css; charset=utf-8");
  }
  if (restLower == "remote.js")
  {
    const auto js = embeddedUiJs();
    if (js.isEmpty())
      return notFound();
    return textResponse(200, js, "application/javascript; charset=utf-8");
  }
  if (restLower == "production.css")
  {
    const auto css = embeddedProductionCss();
    if (css.isEmpty())
      return notFound();
    return textResponse(200, css, "text/css; charset=utf-8");
  }
  if (restLower == "production.js")
  {
    const auto js = embeddedProductionJs();
    if (js.isEmpty())
      return notFound();
    return textResponse(200, js, "application/javascript; charset=utf-8");
  }
  return notFound();
}

HttpResponse RemoteControlApi::handle(const HttpRequest& request) const
{
  // Vista de produção: pública (sem token) — QR banal para monitores de equipa.
  {
    auto path = request.path.trim();
    while (path.endsWithChar('/') && path.length() > 1)
      path = path.dropLastCharacters(1);
    const auto pathLower = path.toLowerCase();
    const bool isProdPage = pathLower == "/production" || pathLower == "/production.html";
    const bool isProdCss = pathLower == "/production.css";
    const bool isProdJs = pathLower == "/production.js";
    const bool isProdApi = pathLower == "/api/production";
    if (isProdPage || isProdCss || isProdJs || isProdApi)
    {
      if (request.method == "OPTIONS")
      {
        HttpResponse r;
        r.statusCode = 204;
        return r;
      }
      if (request.method != "GET" && request.method != "HEAD")
        return notFound();
      if (isProdPage)
        return textResponse(200, embeddedProductionHtml(), "text/html; charset=utf-8");
      if (isProdCss || isProdJs)
        return handleAsset(pathLower.substring(1));
      return handleProduction();
    }
  }

  const auto restOpt = stripTokenPrefix(request.path, accessTokenValue);
  if (! restOpt.has_value())
    return notFound();

  const auto rest = *restOpt;
  const auto restLower = rest.toLowerCase();

  if (rest.isEmpty() || restLower == "index.html")
  {
    if (request.method != "GET" && request.method != "HEAD")
      return notFound();
    return textResponse(200, embeddedUiHtml(), "text/html; charset=utf-8");
  }

  if (restLower == "remote.css" || restLower == "remote.js")
  {
    if (request.method != "GET" && request.method != "HEAD")
      return notFound();
    return handleAsset(restLower);
  }

  if (restLower == "api/state")
  {
    if (request.method != "GET")
      return notFound();
    return handleState();
  }

  if (restLower.startsWith("api/cues"))
  {
    if (request.method != "GET")
      return notFound();
    return handleCatalog(request.query);
  }

  if (restLower == "api/command")
  {
    if (request.method != "POST")
      return notFound();
    if (request.body.length() > kMaxBodyBytes)
    {
      auto err = new juce::DynamicObject();
      err->setProperty("ok", false);
      err->setProperty("error", cuedeck::u8s(u8"Pedido demasiado grande."));
      return jsonResponse(413, juce::var(err));
    }
    return handleCommand(request.body);
  }

  if (request.method == "OPTIONS"
      && (restLower == "api/state" || restLower == "api/command"
          || restLower.startsWith("api/cues") || rest.isEmpty()))
  {
    HttpResponse r;
    r.statusCode = 204;
    return r;
  }

  return notFound();
}

HttpResponse RemoteControlApi::handleState() const
{
  if (! stateProvider)
  {
    auto err = new juce::DynamicObject();
    err->setProperty("error", cuedeck::u8s(u8"Estado indisponível."));
    return jsonResponse(503, juce::var(err));
  }

  const auto snap = stateProvider();
  auto root = new juce::DynamicObject();
  root->setProperty("protocolVersion", snap.protocolVersion);
  root->setProperty("sessionId", snap.sessionId);
  root->setProperty("projectRevision", (int) snap.projectRevision);
  root->setProperty("standbyRevision", (int) snap.standbyRevision);
  root->setProperty("catalogRevision", (int) snap.catalogRevision);
  root->setProperty("projectName", snap.projectName);
  root->setProperty("mode", snap.mode);
  root->setProperty("activeVoices", snap.activeVoices);
  root->setProperty("activeClients", snap.activeClients);
  root->setProperty("panicked", snap.panicked);
  root->setProperty("generalPause", snap.generalPause);
  root->setProperty("status", snap.status);

  auto standby = new juce::DynamicObject();
  standby->setProperty("id", snap.standby.id);
  standby->setProperty("number", snap.standby.number);
  standby->setProperty("name", snap.standby.name);
  standby->setProperty("index", snap.standby.index);
  if (snap.standby.durationSec >= 0.0)
    standby->setProperty("durationSec", snap.standby.durationSec);
  standby->setProperty("eligible", snap.standby.eligible);
  standby->setProperty("transition", snap.standby.transition);
  root->setProperty("standby", juce::var(standby));

  root->setProperty("buses", juce::var(snap.buses));
  root->setProperty("slots", juce::var(snap.slots));
  root->setProperty("cues", juce::var(snap.cues));

  juce::Array<juce::var> voices;
  for (const auto& v : snap.voices)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("instanceId", v.instanceId);
    o->setProperty("cueId", v.cueId);
    o->setProperty("label", v.label);
    o->setProperty("elapsedSec", v.elapsedSec);
    o->setProperty("remainingSec", v.remainingSec);
    if (v.durationSec >= 0.0)
      o->setProperty("durationSec", v.durationSec);
    o->setProperty("progress", v.progress);
    o->setProperty("regionStartSec", v.regionStartSec);
    o->setProperty("regionEndSec", v.regionEndSec);
    o->setProperty("playing", v.playing);
    o->setProperty("paused", v.paused);
    o->setProperty("loop", v.loop);
    voices.add(juce::var(o));
  }
  root->setProperty("voices", juce::var(voices));
  root->setProperty("pads", juce::var(snap.pads));
  if (snap.showStopwatch.isNotEmpty())
    root->setProperty("showStopwatch", snap.showStopwatch);
  return jsonResponse(200, juce::var(root));
}

HttpResponse RemoteControlApi::handleProduction() const
{
  if (! productionProvider)
  {
    auto err = new juce::DynamicObject();
    err->setProperty("error", cuedeck::u8s(u8"Vista de produção indisponível."));
    return jsonResponse(503, juce::var(err));
  }

  const auto snap = productionProvider();
  auto root = new juce::DynamicObject();
  root->setProperty("protocolVersion", snap.protocolVersion);
  root->setProperty("sessionId", snap.sessionId);
  root->setProperty("projectRevision", (int) snap.projectRevision);
  root->setProperty("catalogRevision", (int) snap.catalogRevision);
  root->setProperty("projectName", snap.projectName);
  root->setProperty("mode", snap.mode);
  root->setProperty("status", snap.status);
  root->setProperty("panicked", snap.panicked);
  root->setProperty("generalPause", snap.generalPause);
  root->setProperty("totalCues", snap.totalCues);
  root->setProperty("showStopwatch", snap.showStopwatch);
  root->setProperty("showStopwatchActive", snap.showStopwatchActive);
  root->setProperty("pageMessage", snap.pageMessage);
  root->setProperty("endingWarnMessage", snap.endingWarnMessage);
  root->setProperty("prefsRevision", (int) snap.prefsRevision);

  auto* current = new juce::DynamicObject();
  current->setProperty("present", snap.current.present);
  current->setProperty("id", snap.current.id);
  current->setProperty("number", snap.current.number);
  current->setProperty("name", snap.current.name);
  current->setProperty("type", snap.current.type);
  current->setProperty("elapsedSec", snap.current.elapsedSec);
  current->setProperty("remainingSec", snap.current.remainingSec);
  if (snap.current.durationSec >= 0.0)
    current->setProperty("durationSec", snap.current.durationSec);
  current->setProperty("playing", snap.current.playing);
  current->setProperty("paused", snap.current.paused);
  root->setProperty("current", juce::var(current));

  auto* next = new juce::DynamicObject();
  next->setProperty("present", snap.next.present);
  next->setProperty("id", snap.next.id);
  next->setProperty("number", snap.next.number);
  next->setProperty("name", snap.next.name);
  next->setProperty("type", snap.next.type);
  next->setProperty("transition", snap.next.transition);
  if (snap.next.durationSec >= 0.0)
    next->setProperty("durationSec", snap.next.durationSec);
  next->setProperty("startsMode", snap.next.startsMode);
  if (snap.next.startsMode == "countdown" && snap.next.startsInSec >= 0.0)
    next->setProperty("startsInSec", snap.next.startsInSec);
  root->setProperty("next", juce::var(next));

  root->setProperty("cues", juce::var(snap.cues));
  return jsonResponse(200, juce::var(root));
}

HttpResponse RemoteControlApi::handleCatalog(const juce::String& query) const
{
  if (! catalogProvider)
  {
    auto err = new juce::DynamicObject();
    err->setProperty("error", cuedeck::u8s(u8"Catálogo indisponível."));
    return jsonResponse(503, juce::var(err));
  }

  int offset = juce::jmax(0, queryInt(query, "offset", 0));
  int limit = juce::jlimit(1, 500, queryInt(query, "limit", 100));
  const auto page = catalogProvider(offset, limit);

  auto root = new juce::DynamicObject();
  root->setProperty("catalogRevision", (int) page.catalogRevision);
  root->setProperty("offset", page.offset);
  root->setProperty("limit", page.limit);
  root->setProperty("total", page.total);
  root->setProperty("cues", juce::var(page.cues));
  return jsonResponse(200, juce::var(root));
}

bool RemoteControlApi::rememberCommandId(const juce::String& commandId) const
{
  if (commandId.isEmpty())
    return false;

  const juce::ScopedLock lock(dedupeLock);
  for (const auto& id : recentCommandIds)
    if (id == commandId)
      return true;

  recentCommandIds.push_back(commandId);
  while ((int) recentCommandIds.size() > kMaxCommandIdMemory)
    recentCommandIds.pop_front();
  return false;
}

HttpResponse RemoteControlApi::handleCommand(const juce::String& body) const
{
  auto parsed = juce::JSON::parse(body);
  if (! parsed.isObject())
  {
    auto err = new juce::DynamicObject();
    err->setProperty("ok", false);
    err->setProperty("error", cuedeck::u8s(u8"JSON inválido."));
    return jsonResponse(400, juce::var(err));
  }

  const auto command = parsed.getProperty("command", {}).toString().trim().toLowerCase();
  if (command.isEmpty())
  {
    auto err = new juce::DynamicObject();
    err->setProperty("ok", false);
    err->setProperty("error", "Campo command em falta.");
    return jsonResponse(400, juce::var(err));
  }

  const auto commandId = parsed.getProperty("commandId", {}).toString().trim();
  if (commandId.isNotEmpty() && rememberCommandId(commandId))
  {
    auto ok = new juce::DynamicObject();
    ok->setProperty("ok", true);
    ok->setProperty("duplicate", true);
    return jsonResponse(200, juce::var(ok));
  }

  if (command == "set_gain")
  {
    if (! parsed.hasProperty("gainDb"))
    {
      auto err = new juce::DynamicObject();
      err->setProperty("ok", false);
      err->setProperty("error", cuedeck::u8s(u8"gainDb em falta."));
      return jsonResponse(400, juce::var(err));
    }
    const auto gainVar = parsed.getProperty("gainDb", juce::var());
    if (gainVar.isString() || gainVar.isVoid() || gainVar.isUndefined())
    {
      auto err = new juce::DynamicObject();
      err->setProperty("ok", false);
      err->setProperty("error", cuedeck::u8s(u8"gainDb inválido."));
      return jsonResponse(400, juce::var(err));
    }
    const double gainDb = (double) gainVar;
    if (! std::isfinite(gainDb) || gainDb < kGainMinDb || gainDb > kGainMaxDb)
    {
      auto err = new juce::DynamicObject();
      err->setProperty("ok", false);
      err->setProperty("error", cuedeck::u8s(u8"Ganho fora dos limites (−60 … +12 dB)."));
      return jsonResponse(400, juce::var(err));
    }
  }

  if (! commandHandler)
  {
    auto err = new juce::DynamicObject();
    err->setProperty("ok", false);
    err->setProperty("error", cuedeck::u8s(u8"Comandos indisponíveis."));
    return jsonResponse(503, juce::var(err));
  }

  const auto error = commandHandler(command, parsed);
  auto ok = new juce::DynamicObject();
  ok->setProperty("ok", error.isEmpty());
  if (error.isNotEmpty())
    ok->setProperty("error", error);
  return jsonResponse(error.isEmpty() ? 200 : 400, juce::var(ok));
}
}
