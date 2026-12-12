#include "remote/RemoteControlApi.h"

#include <juce_data_structures/juce_data_structures.h>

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
}

void RemoteControlApi::setStateProvider(StateProvider provider)
{
  stateProvider = std::move(provider);
}

void RemoteControlApi::setCommandHandler(CommandHandler handler)
{
  commandHandler = std::move(handler);
}

void RemoteControlApi::setAccessToken(const juce::String& token)
{
  accessTokenValue = token.trim();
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
  // Inspiração: tipografia mega 404 com gradient-clip (Piccalilli),
  // fundo escuro + orb suave (Midnight Gradient / remote_ui),
  // entrada fade + softFloat (JesseArmenio / Error Pages Lab), prefers-reduced-motion.
  return juce::String::fromUTF8(R"HTML(<!DOCTYPE html>
<html lang="pt">
<head>
  <meta charset="utf-8"/>
  <meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover"/>
  <title>QDec · Acesso</title>
  <style>
    :root {
      --bg: #12151a;
      --surface: #1c222b;
      --text: #e8edf4;
      --muted: #9aa7b8;
      --accent: #3d9cf0;
      --glow: rgba(61, 156, 240, 0.35);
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
        radial-gradient(700px 420px at 85% 110%, #152033 0%, transparent 50%),
        var(--bg);
      display: grid;
      place-items: center;
      padding: 28px 20px;
      overflow-x: hidden;
    }
    .stage {
      position: relative;
      width: min(34rem, 100%);
      text-align: center;
      isolation: isolate;
    }
    .orb {
      position: absolute;
      inset: -18% -10% auto;
      height: 14rem;
      border-radius: 50%;
      background: radial-gradient(circle, var(--glow) 0%, transparent 68%);
      filter: blur(8px);
      z-index: -1;
      animation: pulse 5.5s ease-in-out infinite;
      pointer-events: none;
    }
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
      opacity: 0;
      animation:
        riseIn 0.9s cubic-bezier(0.16, 1, 0.3, 1) 0.08s forwards,
        softFloat 4.8s ease-in-out 1.1s infinite;
      user-select: none;
    }
    .card {
      margin-top: 1.25rem;
      padding: 1.35rem 1.4rem 1.5rem;
      border-radius: 16px;
      border: 1px solid #2a3442;
      background: color-mix(in srgb, var(--surface) 92%, transparent);
      box-shadow: 0 18px 48px rgba(0, 0, 0, 0.28);
      opacity: 0;
      transform: translateY(12px);
      animation: fadeUp 0.75s cubic-bezier(0.16, 1, 0.3, 1) 0.28s forwards;
    }
    .brand {
      display: inline-block;
      margin: 0 0 0.65rem;
      font-size: 0.78rem;
      font-weight: 700;
      letter-spacing: 0.22em;
      text-transform: uppercase;
      color: var(--accent);
      text-shadow: 0 0 24px var(--glow);
    }
    h1 {
      margin: 0;
      font-size: clamp(1.15rem, 3.4vw, 1.4rem);
      font-weight: 650;
      line-height: 1.45;
      letter-spacing: 0.01em;
    }
    .hint {
      margin: 0.85rem 0 0;
      color: var(--muted);
      font-size: 0.92rem;
      line-height: 1.5;
    }
    @keyframes riseIn {
      from { opacity: 0; transform: translateY(18px) scale(0.98); filter: blur(4px); }
      to   { opacity: 1; transform: translateY(0) scale(1); filter: blur(0); }
    }
    @keyframes fadeUp {
      to { opacity: 1; transform: translateY(0); }
    }
    @keyframes softFloat {
      0%, 100% { transform: translateY(0); }
      50%      { transform: translateY(-10px); }
    }
    @keyframes pulse {
      0%, 100% { opacity: 0.55; transform: scale(1); }
      50%      { opacity: 0.9; transform: scale(1.06); }
    }
    @media (prefers-reduced-motion: reduce) {
      .orb, .code, .card { animation: none !important; opacity: 1; transform: none; filter: none; }
    }
  </style>
</head>
<body>
  <div class="stage">
    <div class="orb" aria-hidden="true"></div>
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

juce::String RemoteControlApi::embeddedUiHtml()
{
  // Pedidos relativos (api/state) para funcionar sob /r/<token>/.
  return juce::String::fromUTF8(R"HTML(<!DOCTYPE html>
<html lang="pt">
<head>
  <meta charset="utf-8"/>
  <meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover"/>
  <title>CueDeck Remoto</title>
  <style>
    :root {
      --bg: #12151a;
      --surface: #1c222b;
      --text: #e8edf4;
      --muted: #9aa7b8;
      --go: #2f9e6b;
      --stop: #c45c4a;
      --radius: 12px;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      font-family: "Segoe UI", system-ui, sans-serif;
      background: radial-gradient(1200px 600px at 20% -10%, #1a3048 0%, var(--bg) 55%);
      color: var(--text);
      min-height: 100vh;
      padding: 16px;
    }
    h1 { font-size: 1.25rem; margin: 0 0 4px; letter-spacing: 0.02em; }
    .sub { color: var(--muted); font-size: 0.9rem; margin-bottom: 16px; }
    .card {
      background: color-mix(in srgb, var(--surface) 92%, transparent);
      border: 1px solid #2a3442;
      border-radius: var(--radius);
      padding: 14px;
      margin-bottom: 14px;
    }
    .row { display: flex; flex-wrap: wrap; gap: 10px; }
    button {
      appearance: none;
      border: 0;
      border-radius: 10px;
      padding: 16px 18px;
      font-size: 1.05rem;
      font-weight: 650;
      color: #fff;
      min-width: 96px;
      flex: 1 1 96px;
      cursor: pointer;
    }
    button:active { transform: scale(0.98); }
    .go { background: var(--go); }
    .stop { background: var(--stop); }
    .pause { background: #4a5a70; }
    .panic { background: #8b2e2e; }
    .meta { font-size: 0.92rem; line-height: 1.45; color: var(--muted); }
    .meta strong { color: var(--text); font-weight: 600; }
    label { display: block; font-size: 0.85rem; color: var(--muted); margin: 8px 0 4px; }
    input[type=range] { width: 100%; }
    .bus { margin-bottom: 10px; }
    .err { color: #f0a0a0; font-size: 0.85rem; min-height: 1.2em; }
  </style>
</head>
<body>
  <h1>CueDeck</h1>
  <div class="sub">Controlo remoto · acesso por link secreto</div>

  <div class="card">
    <div class="row">
      <button class="go" id="btnGo" type="button">GO</button>
      <button class="pause" id="btnPause" type="button">Pause</button>
      <button class="stop" id="btnStop" type="button">Stop</button>
      <button class="panic" id="btnPanic" type="button">Panic</button>
    </div>
  </div>

  <div class="card">
    <div class="meta" id="standby">Standby: —</div>
    <div class="meta" id="mode">Modo: —</div>
    <div class="meta" id="voices">Vozes: —</div>
    <div class="meta" id="voiceList"></div>
    <div class="meta" id="stopwatch">Cronómetro: —</div>
    <div class="meta" id="clients">Clientes: —</div>
    <div class="meta" id="status">Estado: —</div>
    <div class="err" id="err"></div>
  </div>

  <div class="card">
    <div class="meta"><strong>Volumes</strong></div>
    <div id="buses"></div>
  </div>

  <div class="card">
    <div class="meta"><strong>Saídas / slots</strong></div>
    <div class="meta" id="slots">—</div>
  </div>

  <script>
    const errEl = document.getElementById('err');
    function setErr(msg) { errEl.textContent = msg || ''; }

    async function postCommand(command, extra) {
      setErr('');
      try {
        const body = Object.assign({ command: command }, extra || {});
        const res = await fetch('api/command', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(body)
        });
        const data = await res.json().catch(() => ({}));
        if (!res.ok) setErr(data.error || ('Erro ' + res.status));
        else if (data.error) setErr(data.error);
        await refreshState();
      } catch (e) {
        setErr('Falha de rede: ' + (e && e.message ? e.message : e));
      }
    }

    document.getElementById('btnGo').onclick = () => postCommand('go');
    document.getElementById('btnPause').onclick = () => postCommand('pause');
    document.getElementById('btnStop').onclick = () => postCommand('stop');
    document.getElementById('btnPanic').onclick = () => postCommand('panic');

    function renderBuses(buses) {
      const host = document.getElementById('buses');
      host.innerHTML = '';
      (buses || []).forEach(bus => {
        const wrap = document.createElement('div');
        wrap.className = 'bus';
        const label = document.createElement('label');
        label.textContent = (bus.name || bus.id) + ' (' + (bus.gainDb != null ? Number(bus.gainDb).toFixed(1) : '0') + ' dB)';
        const range = document.createElement('input');
        range.type = 'range';
        range.min = '-60';
        range.max = '12';
        range.step = '0.5';
        range.value = bus.gainDb != null ? bus.gainDb : 0;
        range.oninput = () => { label.textContent = (bus.name || bus.id) + ' (' + Number(range.value).toFixed(1) + ' dB)'; };
        range.onchange = () => postCommand('set_gain', { busId: bus.id, gainDb: Number(range.value) });
        wrap.appendChild(label);
        wrap.appendChild(range);
        host.appendChild(wrap);
      });
      if (!(buses || []).length) host.textContent = 'Sem buses.';
    }

    async function refreshState() {
      try {
        const res = await fetch('api/state', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const s = await res.json();
        const standby = s.standby || {};
        document.getElementById('standby').innerHTML =
          '<strong>Standby:</strong> ' +
          ([standby.number, standby.name].filter(Boolean).join(' — ') || '—');
        document.getElementById('mode').innerHTML =
          '<strong>Modo:</strong> ' + (s.mode || '—') +
          (s.panicked ? ' · <span style="color:#f0a0a0">PANIC</span>' : '');
        const voiceRows = s.voices || [];
        document.getElementById('voices').innerHTML =
          '<strong>Vozes:</strong> ' + (s.activeVoices != null ? s.activeVoices : voiceRows.length);
        const fmt = (sec) => {
          const n = Number(sec);
          if (!isFinite(n) || n < 0) return '—';
          const m = Math.floor(n / 60);
          const s2 = Math.floor(n % 60);
          return m + ':' + String(s2).padStart(2, '0');
        };
        document.getElementById('voiceList').innerHTML = voiceRows.length
          ? voiceRows.map(v => {
              const name = v.label || v.cueId || '—';
              const state = v.playing ? '' : ' (pausa)';
              return '<div>· ' + name + state
                + ' · ' + fmt(v.elapsedSec) + ' / rest. ' + fmt(v.remainingSec) + '</div>';
            }).join('')
          : '<div style="opacity:0.7">Nenhuma voz activa.</div>';
        document.getElementById('stopwatch').innerHTML =
          '<strong>Cronómetro do espectáculo:</strong> '
          + (s.showStopwatch ? s.showStopwatch : '—');
        document.getElementById('clients').innerHTML =
          '<strong>Clientes:</strong> ' + (s.activeClients != null ? s.activeClients : '—');
        document.getElementById('status').innerHTML =
          '<strong>Estado:</strong> ' + (s.status || '—');
        renderBuses(s.buses);
        const slots = (s.slots || []).map(sl => {
          const flags = [
            sl.master ? 'master' : null,
            sl.open ? 'aberto' : 'fechado',
            sl.enabled ? 'activo' : 'inactivo'
          ].filter(Boolean).join(', ');
          return (sl.deviceName || sl.id) + ' (' + flags + ')';
        });
        document.getElementById('slots').textContent = slots.length ? slots.join(' · ') : '—';
        setErr('');
      } catch (e) {
        setErr('Estado indisponível: ' + (e && e.message ? e.message : e));
      }
    }

    refreshState();
    setInterval(refreshState, 1000);
  </script>
</body>
</html>
)HTML");
}

HttpResponse RemoteControlApi::handle(const HttpRequest& request) const
{
  const auto restOpt = stripTokenPrefix(request.path, accessTokenValue);
  if (! restOpt.has_value())
    return notFound();

  const auto rest = *restOpt;
  const auto restLower = rest.toLowerCase();

  if (rest.isEmpty() || restLower == "index.html")
  {
    if (request.method != "GET")
      return notFound();
    return textResponse(200, embeddedUiHtml(), "text/html; charset=utf-8");
  }

  if (restLower == "api/state")
  {
    if (request.method != "GET")
      return notFound();
    return handleState();
  }

  if (restLower == "api/command")
  {
    if (request.method != "POST")
      return notFound();
    return handleCommand(request.body);
  }

  // OPTIONS sob o prefixo autenticado (CORS preflight).
  if (request.method == "OPTIONS"
      && (restLower == "api/state" || restLower == "api/command" || rest.isEmpty()))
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
    err->setProperty("error", "Estado indisponível.");
    return jsonResponse(503, juce::var(err));
  }

  const auto snap = stateProvider();
  auto root = new juce::DynamicObject();
  root->setProperty("mode", snap.mode);
  root->setProperty("activeVoices", snap.activeVoices);
  root->setProperty("activeClients", snap.activeClients);
  root->setProperty("panicked", snap.panicked);
  root->setProperty("status", snap.status);

  auto standby = new juce::DynamicObject();
  standby->setProperty("id", snap.standbyId);
  standby->setProperty("number", snap.standbyNumber);
  standby->setProperty("name", snap.standbyName);
  standby->setProperty("index", snap.standbyIndex);
  root->setProperty("standby", juce::var(standby));

  root->setProperty("buses", juce::var(snap.buses));
  root->setProperty("slots", juce::var(snap.slots));
  root->setProperty("cues", juce::var(snap.cues));

  juce::Array<juce::var> voices;
  for (const auto& v : snap.voices)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("cueId", v.cueId);
    o->setProperty("label", v.label);
    o->setProperty("elapsedSec", v.elapsedSec);
    o->setProperty("remainingSec", v.remainingSec);
    o->setProperty("playing", v.playing);
    voices.add(juce::var(o));
  }
  root->setProperty("voices", juce::var(voices));
  if (snap.showStopwatch.isNotEmpty())
    root->setProperty("showStopwatch", snap.showStopwatch);
  return jsonResponse(200, juce::var(root));
}

HttpResponse RemoteControlApi::handleCommand(const juce::String& body) const
{
  auto parsed = juce::JSON::parse(body);
  if (! parsed.isObject())
  {
    auto err = new juce::DynamicObject();
    err->setProperty("error", "JSON inválido.");
    return jsonResponse(400, juce::var(err));
  }

  const auto command = parsed.getProperty("command", {}).toString().trim().toLowerCase();
  if (command.isEmpty())
  {
    auto err = new juce::DynamicObject();
    err->setProperty("error", "Campo command em falta.");
    return jsonResponse(400, juce::var(err));
  }

  if (! commandHandler)
  {
    auto err = new juce::DynamicObject();
    err->setProperty("error", "Comandos indisponíveis.");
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
