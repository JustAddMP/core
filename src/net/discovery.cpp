#include <winsock2.h>
#include <windows.h>
#include "net/discovery.h"

namespace mc::net {
Discovery::~Discovery() {
    if (socket_ != INVALID_SOCKET) closesocket(socket_);
}

bool Discovery::Open(bool lan, uint16_t port, const std::string& game, const std::string& name,
                     const std::string& version, int capacity, const std::string& mode, uint16_t query) {
    if (socket_ != INVALID_SOCKET || !port || capacity < 1 || capacity > 254) return false;
    for (const auto* field : {&game, &name, &version, &mode}) {
        if (field->empty() || field->size() > 64) return false;
        for (unsigned char c : *field) if (c < 32 || c == '"' || c == '\\') return false;
    }
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) return false;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(query);
    addr.sin_addr.s_addr = htonl(lan ? INADDR_ANY : INADDR_LOOPBACK);
    u_long nonblocking = 1;
    if (ioctlsocket(s, FIONBIO, &nonblocking) ||
        bind(s, reinterpret_cast<sockaddr*>(&addr), sizeof(addr))) {
        closesocket(s);
        return false;
    }
    socket_ = s;
    prefix_ = "{\"v\":1,\"game\":\"" + game + "\",\"name\":\"" + name + "\",\"port\":" +
        std::to_string(port) + ",\"capacity\":" + std::to_string(capacity) + ",\"version\":\"" +
        version + "\",\"mode\":\"" + mode + "\",\"players\":";
    return true;
}

void Discovery::Poll(int players) {
    if (socket_ == INVALID_SOCKET) return;
    const auto now = GetTickCount64();
    if (now >= nextWindow_) {
        nextWindow_ = now + 1000;
        remaining_ = 32;
    }
    for (int i=0; i<8 && remaining_; ++i) {
        char buf[32];
        sockaddr_in peer{};
        int len = sizeof(peer);
        const int size = recvfrom(socket_, buf, sizeof(buf), 0, reinterpret_cast<sockaddr*>(&peer), &len);
        if (size == SOCKET_ERROR) break;
        if (size != 7 || memcmp(buf, "JAMP/1?", 7)) continue;
        const uint32_t ip = ntohl(peer.sin_addr.s_addr);
        if ((ip >> 24) != 127 && (ip >> 24) != 10 && (ip >> 20) != 0xac1 &&
            (ip >> 16) != 0xc0a8 && (ip >> 16) != 0xa9fe) continue;
        --remaining_;
        const auto reply = prefix_ + std::to_string(players) + "}";
        sendto(socket_, reply.data(), static_cast<int>(reply.size()), 0,
               reinterpret_cast<sockaddr*>(&peer), len);
    }
}
}  // namespace mc::net
