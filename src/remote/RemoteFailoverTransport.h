#pragma once

#include "remote/RemoteFailoverSession.h"

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>
#include <memory>

namespace cuedeck::remote
{
enum class FailoverRole
{
  Off,
  Principal,
  Reserva
};

/**
 * MVP LAN TCP: Principal escuta; Reserva liga.
 * Heartbeat + StateSnapshot + CommandMirror (GO/Stop/PANIC) com sequence monotónico.
 */
class RemoteFailoverTransport final : private juce::Thread,
                                      private juce::Timer
{
public:
  RemoteFailoverTransport();
  ~RemoteFailoverTransport() override;

  void setRole(FailoverRole role);
  FailoverRole role() const noexcept { return role_.load(); }

  void setListenPort(int port) noexcept { listenPort_ = juce::jlimit(1024, 65535, port); }
  int listenPort() const noexcept { return listenPort_; }
  void setPeerHost(const juce::String& host) { peerHost_ = host; }
  juce::String peerHost() const { return peerHost_; }

  void setSessionId(const juce::String& id);
  juce::String sessionId() const;

  void setProjectHash(const juce::String& hash) { projectHash_ = hash; }
  juce::String projectHash() const { return projectHash_; }
  juce::String peerProjectHash() const { return peerProjectHash_; }

  bool start();
  void stop();
  bool isConnected() const noexcept { return connected_.load(); }
  std::int64_t msSinceLastHeartbeat() const noexcept;

  void publishStateSnapshot(const juce::var& state);
  void mirrorCommand(const juce::String& command, const juce::var& args = {});
  void requestTakeover();

  std::function<void(const juce::String& command, const juce::var& args)> onMirroredCommand;
  std::function<void()> onTakeoverRequested;
  std::function<void()> onConnectionChanged;

  juce::String statusText() const;

private:
  void run() override;
  void timerCallback() override;
  void handleLine(const juce::String& line);
  bool sendEnvelope(const FailoverEventEnvelope& env);
  void markHeartbeat();

  RemoteFailoverSession session_;
  std::atomic<FailoverRole> role_ { FailoverRole::Off };
  int listenPort_ = 17891;
  juce::String peerHost_ { "127.0.0.1" };
  juce::String projectHash_;
  juce::String peerProjectHash_;

  std::unique_ptr<juce::StreamingSocket> server_;
  std::unique_ptr<juce::StreamingSocket> socket_;
  juce::CriticalSection ioLock_;
  juce::MemoryOutputStream writeBuf_;
  juce::String readAccum_;

  std::atomic<bool> connected_ { false };
  std::atomic<std::int64_t> lastHeartbeatMs_ { 0 };
  std::uint64_t lastSeenSequence_ = 0;
  bool takeoverActive_ = false;
};
}
