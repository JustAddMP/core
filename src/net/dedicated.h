#pragma once
// A game-free native host. A game adapter installs its policy and per-player
// callbacks on session before calling Start. All calls use one polling thread.
#include "mc/game_info.h"
#include "net/lobby.h"
#include "net/udp_transport.h"

namespace mc::net {

inline SessionConfig NativeConfig(std::string name) {
    SessionConfig config;
    config.playerName = std::move(name);
    config.modBuild = ModBuildNumber();
    config.modName = GetGameInfo().modName;
    config.gameId = config.modName;
    return config;
}

class Dedicated {
    static UdpOptions Options(bool lan) {
        UdpOptions options;
        options.loopbackOnly = !lan;
        options.maxPeersPerAddress = kMaxPlayers;
        return options;
    }
    UdpTransport transport_;
public:
    Session session;
    Lobby lobby;

    explicit Dedicated(SessionConfig config, bool lan = false)
        : transport_(Options(lan)), session(transport_, std::move(config)) {}
    Dedicated(const Dedicated&) = delete;
    Dedicated& operator=(const Dedicated&) = delete;

    bool Start(uint16_t port, int mode) {
        if (!session.authorizeApp || session.Config().gameId.empty() || session.Config().privateHost ||
            mode < 0 || mode > 254 || !session.Host(port)) return false;
        lobby.Attach(session);
        lobby.SetMode(mode);
        lobby.SetInGame(true, mode);
        return true;
    }
    uint16_t Port() const { return transport_.BoundPort(); }
    void Poll() {
        session.Poll();
        lobby.Tick();
    }
    void Stop() {
        lobby.Detach();
        session.Leave();
    }
};

}  // namespace mc::net
