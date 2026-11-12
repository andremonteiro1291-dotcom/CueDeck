#include "persistence/ProjectStore.h"

namespace cuedeck::persistence
{
namespace
{
juce::String newId()
{
  return juce::Uuid().toDashedString();
}
}

Project ProjectStore::makeDemoProject()
{
  Project p;
  p.schemaVersion = 1;
  p.id = newId();
  p.name = "Espetáculo 01";
  p.sampleRate = 48000;

  p.buses.push_back({ "bus.pa", "PA", "PA", 0.0, false });
  p.buses.push_back({ "bus.preview", "Preview", "Preview", -6.0, false });
  p.buses.push_back({ "bus.palco", "PALCO", "Palco", -3.0, false });
  p.buses.push_back({ "bus.click", "CLICK", "Click", 0.0, false });

  CueDefinition c1;
  c1.id = newId();
  c1.number = "01";
  c1.name = "Ambiente sala";
  c1.type = "Audio";
  c1.mediaPath = "assets/demo/sine_440.wav";
  c1.busSends.push_back({ "bus.pa", 0.0 });
  p.cues.push_back(c1);

  CueDefinition c2;
  c2.id = newId();
  c2.number = "02";
  c2.name = "Abertura musical";
  c2.type = "Audio";
  c2.mediaPath = "assets/demo/sine_440.wav";
  c2.busSends.push_back({ "bus.pa", -3.0 });
  p.cues.push_back(c2);

  CueDefinition c3;
  c3.id = newId();
  c3.number = "03";
  c3.name = "Voz apresentação";
  c3.type = "Audio";
  c3.mediaPath = "assets/demo/sine_440.wav";
  c3.busSends.push_back({ "bus.pa", -3.0 });
  p.cues.push_back(c3);

  p.routing.push_back({ "bus.pa", "dev.wasapi.default", { 0, 1 } });
  p.routing.push_back({ "bus.preview", "dev.wasapi.default", { 2, 3 } });

  return p;
}

void ProjectStore::setProject(Project next)
{
  project = std::move(next);
  dirty = true;
}

juce::var ProjectStore::toVar() const
{
  auto* root = new juce::DynamicObject();
  root->setProperty("schemaVersion", project.schemaVersion);
  root->setProperty("id", project.id);
  root->setProperty("name", project.name);
  root->setProperty("sampleRate", project.sampleRate);

  juce::Array<juce::var> cues;
  for (const auto& c : project.cues)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("id", c.id);
    o->setProperty("number", c.number);
    o->setProperty("name", c.name);
    o->setProperty("type", c.type);
    o->setProperty("mediaPath", c.mediaPath);
    juce::Array<juce::var> sends;
    for (const auto& s : c.busSends)
    {
      auto* so = new juce::DynamicObject();
      so->setProperty("busId", s.busId);
      so->setProperty("gainDb", s.gainDb);
      sends.add(juce::var(so));
    }
    o->setProperty("busSends", juce::var(sends));
    cues.add(juce::var(o));
  }
  root->setProperty("cues", juce::var(cues));

  juce::Array<juce::var> buses;
  for (const auto& b : project.buses)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("id", b.id);
    o->setProperty("name", b.name);
    o->setProperty("role", b.role);
    o->setProperty("gainDb", b.gainDb);
    o->setProperty("muted", b.muted);
    buses.add(juce::var(o));
  }
  root->setProperty("buses", juce::var(buses));

  juce::Array<juce::var> routing;
  for (const auto& r : project.routing)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("busId", r.busId);
    o->setProperty("deviceEndpointId", r.deviceEndpointId);
    juce::Array<juce::var> ch;
    for (auto c : r.channels)
      ch.add(c);
    o->setProperty("channels", juce::var(ch));
    routing.add(juce::var(o));
  }
  root->setProperty("routing", juce::var(routing));

  return juce::var(root);
}

bool ProjectStore::fromVar(const juce::var& root, juce::String& error)
{
  if (! root.isObject())
  {
    error = "Raiz JSON inválida.";
    return false;
  }

  Project next;
  next.schemaVersion = (int) root["schemaVersion"];
  if (next.schemaVersion != 1)
  {
    error = "schemaVersion não suportada.";
    return false;
  }

  next.id = root["id"].toString();
  next.name = root["name"].toString();
  next.sampleRate = (int) root["sampleRate"];
  if (next.id.isEmpty() || next.name.isEmpty() || next.sampleRate <= 0)
  {
    error = "Campos obrigatórios em falta.";
    return false;
  }

  if (auto* cues = root["cues"].getArray())
  {
    for (const auto& item : *cues)
    {
      CueDefinition c;
      c.id = item["id"].toString();
      c.number = item["number"].toString();
      c.name = item["name"].toString();
      c.type = item["type"].toString();
      c.mediaPath = item["mediaPath"].toString();
      if (auto* sends = item["busSends"].getArray())
      {
        for (const auto& s : *sends)
          c.busSends.push_back({ s["busId"].toString(), (double) s["gainDb"] });
      }
      next.cues.push_back(std::move(c));
    }
  }

  if (auto* buses = root["buses"].getArray())
  {
    for (const auto& item : *buses)
    {
      BusDefinition b;
      b.id = item["id"].toString();
      b.name = item["name"].toString();
      b.role = item["role"].toString();
      b.gainDb = (double) item["gainDb"];
      b.muted = (bool) item["muted"];
      next.buses.push_back(std::move(b));
    }
  }

  if (auto* routing = root["routing"].getArray())
  {
    for (const auto& item : *routing)
    {
      RoutingEntry r;
      r.busId = item["busId"].toString();
      r.deviceEndpointId = item["deviceEndpointId"].toString();
      if (auto* ch = item["channels"].getArray())
      {
        for (const auto& c : *ch)
          r.channels.push_back((int) c);
      }
      next.routing.push_back(std::move(r));
    }
  }

  // Preview nunca pode herdar silenciosamente o endpoint do PA se estiver em falta:
  // a validação exige entradas explícitas; não inventamos fallback aqui.
  project = std::move(next);
  dirty = false;
  return true;
}

bool ProjectStore::saveToFile(const juce::File& file, juce::String& error)
{
  const auto json = juce::JSON::toString(toVar(), true);
  if (! file.replaceWithText(json))
  {
    error = "Não foi possível escrever o ficheiro.";
    return false;
  }
  dirty = false;
  return true;
}

bool ProjectStore::loadFromFile(const juce::File& file, juce::String& error)
{
  if (! file.existsAsFile())
  {
    error = "Ficheiro inexistente.";
    return false;
  }

  const auto parsed = juce::JSON::parse(file);
  if (parsed.isVoid())
  {
    error = "JSON inválido.";
    return false;
  }

  return fromVar(parsed, error);
}
}
