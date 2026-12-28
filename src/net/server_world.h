#pragma once
// Per-session, single-writer state. Call only from the session thread.
// Seat numbers and entity ids come from the game adapter, never transport peers.
#include "net/session.h"
#include <algorithm>
#include <cmath>

namespace mc::net::authority {

struct Player {
    bool connected = false;
    int health = 100;
    uint64_t entity = 0;
    uint8_t seat = 0;
    uint32_t sequence = 0;
    bool positioned = false;
    std::array<float, 3> position{};
};

template<size_t Capacity>
class BasicWorld {
    static_assert(Capacity > 0 && Capacity <= kNoPlayer);
    std::array<Player, Capacity> players_{};
    uint64_t revision_ = 0;

public:
    uint64_t Revision() const { return revision_; }
    const Player* Find(PlayerId id) const {
        return id < players_.size() && players_[id].connected ? &players_[id] : nullptr;
    }
    bool Connect(PlayerId id) {
        if (id >= players_.size()) return false;
        if (!Find(id)) {
            players_[id] = Player{};
            players_[id].connected = true;
            ++revision_;
        }
        return true;
    }
    void Disconnect(PlayerId id) {
        if (Find(id)) {
            players_[id] = Player{};
            ++revision_;
        }
    }
    PlayerId Occupant(uint64_t entity, uint8_t seat) const {
        if (entity)
            for (PlayerId i = 0; i < players_.size(); ++i)
                if (Find(i) && players_[i].entity == entity && players_[i].seat == seat) return i;
        return kNoPlayer;
    }
    bool Claim(PlayerId id, uint64_t entity, uint8_t seat) {
        if (!entity || Health(id) <= 0) return false;
        auto owner = Occupant(entity, seat);
        if (owner == id) return true;
        if (owner != kNoPlayer) return false;
        players_[id].entity = entity;
        players_[id].seat = seat;
        ++revision_;
        return true;
    }
    void Release(PlayerId id) {
        if (Find(id) && players_[id].entity) {
            players_[id].entity = 0;
            players_[id].seat = 0;
            ++revision_;
        }
    }
    int Health(PlayerId id) const { return Find(id) ? players_[id].health : -1; }
    bool SetHealth(PlayerId id, int hp) {
        if (!Find(id) || hp < 0 || hp > 100) return false;
        if (hp != Health(id)) {
            players_[id].health = hp;
            if (!hp) Release(id);
            ++revision_;
        }
        return true;
    }
    bool Damage(PlayerId victim, int amount) {
        return amount > 0 && Health(victim) > 0 && SetHealth(victim, std::max(0, Health(victim) - amount));
    }
    // maxStep is supplied by the adapter using elapsed server time and game rules.
    bool Move(PlayerId id, uint32_t sequence, const std::array<float, 3>& pos, float maxStep) {
        if (Health(id) <= 0 || !std::isfinite(maxStep) || maxStep < 0) return false;
        auto& p = players_[id];
        if (p.positioned && static_cast<int32_t>(sequence - p.sequence) <= 0) return false;
        double d2 = 0;
        for (size_t i = 0; i < pos.size(); ++i) {
            if (!std::isfinite(pos[i])) return false;
            const double d = double(pos[i]) - p.position[i];
            d2 += d * d;
        }
        if (p.positioned && d2 > double(maxStep) * maxStep) return false;
        p.positioned = true;
        p.position = pos;
        p.sequence = sequence;
        ++revision_;
        return true;
    }
};
using World = BasicWorld<kMaxPlayers>;
}  // namespace mc::net::authority
