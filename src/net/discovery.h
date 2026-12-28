#pragma once
#include <cstdint>
#include <string>

namespace mc::net {

// Only public room metadata is advertised. Poll after the UDP game socket
// has opened. Never prevents direct connections if the discovery port is busy.
class Discovery {
    uintptr_t socket_ = ~uintptr_t(0);
    std::string prefix_;
    uint64_t nextWindow_ = 0;
    int remaining_ = 0;
public:
    Discovery() = default;
    ~Discovery();
    Discovery(const Discovery&) = delete;
    Discovery& operator=(const Discovery&) = delete;
    bool Open(bool lan, uint16_t port, const std::string& game, const std::string& name,
              const std::string& version, int capacity, const std::string& mode, uint16_t query = 27962);
    void Poll(int players);
};

}  // namespace mc::net
