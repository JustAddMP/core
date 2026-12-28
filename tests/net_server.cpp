#include <windows.h>
#include <cstdio>
#include "net/authority.h"
#include "net/udp_transport.h"

using namespace mc::net;
#define CHECK(x) do { if (!(x)) { std::printf("failed line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main() {
    authority::World w;
    CHECK(!w.Connect(kNoPlayer) && w.Connect(0) && w.Connect(1));
    CHECK(w.Claim(0, 1, 0) && w.Claim(1, 1, 1) && !w.Claim(1, 1, 0));
    CHECK(w.Occupant(1, 1) == 1 && w.Damage(0, 101) && !w.Claim(0, 1, 0));
    CHECK(w.Claim(1, 1, 0) && w.Occupant(1, 1) == kNoPlayer);
    CHECK(w.Move(1, UINT32_MAX, {0,0,0}, 2) && w.Move(1, 0, {1,0,0}, 2));
    auto rev = w.Revision();
    CHECK(!w.Move(1, 0, {0,0,0}, 2) && !w.Move(1, 1, {4,0,0}, 2));
    CHECK(!w.Move(1, 1, {NAN,0,0}, 2) && w.Revision() == rev);
    w.Disconnect(1);
    CHECK(w.Occupant(1, 0) == kNoPlayer && w.Connect(1) && !w.Find(1)->positioned);

    UdpOptions o;
    o.loopbackOnly = true;
    UdpTransport a(o), b(o), c(o);
    SessionConfig cfg;
    cfg.gameId = "first";
    Session host(a, cfg), one(b, cfg), two(c, cfg);
    {
        UdpTransport local(o), remote(o);
        SessionConfig solo = cfg;
        solo.privateHost = true;
        Session server(local, solo), guest(remote, cfg);
        CHECK(server.Host(0) && server.IsPrivate());
        CHECK(guest.Join("127.0.0.1:" + std::to_string(local.BoundPort())));
        for (int n=0; n<1500 && guest.State()!=SessionState::Disconnected; ++n) {
            server.Poll();
            guest.Poll();
            Sleep(1);
        }
        CHECK(guest.State()==SessionState::Disconnected && server.Players().size()==1);
    }
    CHECK(host.Host(0) && !host.IsPrivate());
    const auto addr = "127.0.0.1:" + std::to_string(a.BoundPort());
    auto poll = [&] { host.Poll(); one.Poll(); two.Poll(); Sleep(1); };
    for (const char* scope : {"", "second"}) {
        UdpTransport other(o);
        cfg.gameId = scope;
        Session wrong(other, cfg);
        CHECK(wrong.Join(addr));
        for (int n=0; n<1500 && wrong.State()!=SessionState::Disconnected; ++n) {
            poll();
            wrong.Poll();
        }
        CHECK(wrong.State()==SessionState::Disconnected && host.Players().size()==1);
    }
    CHECK(one.Join(addr));
    for (int n=0; n<1500 && !one.IsActive(); ++n) poll();
    CHECK(one.IsActive() && two.Join(addr));
    for (int n=0; n<1500 && (!two.IsActive() || one.Players().size()!=3); ++n) poll();
    CHECK(two.IsActive() && one.Players().size()==3);
    int received=0, blocked=0;
    auto handler=[&](PlayerId, ByteReader&){++received;};
    host.On(100,handler); two.On(100,handler);
    host.authorizeApp=[&](uint16_t id, PlayerId from, PlayerId target, auto payload, Reliability) {
        if (id != 100) return true;
        if (from==one.LocalId() && target==kAllPlayers && payload.size()==1 && payload[0]==1) return true;
        ++blocked;
        return false;
    };
    CHECK(!host.SendToHost(100,{}) && !host.Broadcast(100,{}) && !host.SendTo(two.LocalId(),100,{}));
    CHECK(one.Broadcast(100,{}) && one.SendTo(two.LocalId(),100,{}) && one.SendToHost(100,{}));
    const uint8_t good[] = {1};
    CHECK(one.Broadcast(100,good));
    for (int n=0; n<1500 && (received<2 || blocked<6); ++n) poll();
    CHECK(received==2 && blocked==6);
    std::puts("PASS authoritative state, loopback host, guest dispatch and peer relay");
}
