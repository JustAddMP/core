#include "net/dedicated.h"
#include <chrono>
#include <cstdio>
#include <thread>
using namespace mc::net;

int main() {
    Dedicated host(NativeConfig("Server"));
    if (host.Start(0, 0)) return 1;  // no rules
    host.session.authorizeApp = [](uint16_t id, PlayerId from, PlayerId, auto, Reliability) {
        return from == kHostPlayer && id == Lobby::kMsgState;
    };
    if (!host.Start(0, 2) || !host.Port()) return 2;
    UdpTransport udp;
    Session client(udp, NativeConfig("Guest"));
    Lobby lobby;
    lobby.Attach(client);
    if (!client.Join("127.0.0.1:" + std::to_string(host.Port()))) return 3;
    for (int i=0; i<2000 && !lobby.InGame(); ++i) {
        host.Poll();
        host.session.Flush();
        client.Poll();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    if (!client.IsActive() || client.LocalId() != 1 || !lobby.InGame() || lobby.GameMode() != 2) return 4;
    host.Stop();
    std::puts("PASS native dedicated admission, game scope and mode");
}
