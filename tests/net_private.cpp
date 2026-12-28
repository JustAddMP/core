// Exercise the actual session lifecycle with an in-memory module and Steam disabled.
#include "core/config.h"
#include "dll/coop.h"
#include "mc/game_module.h"
#include "net/session.h"
#include <cstdio>

namespace mc {
class PrivateModule final : public GameModule {
public:
    net::Session* active = nullptr;
    int starts = 0, stops = 0;
    bool AutoHost() const override { return true; }
    void Init(const std::wstring&, const std::string&) override {}
    void RenderTick(float) override {}
    void OnSessionStart(net::Session& s) override { active = &s; ++starts; }
    void OnSessionEnd() override { active = nullptr; ++stops; }
    void OnPlayerLeft(net::PlayerId) override {}
    void SessionTick(float) override {}
};
static PrivateModule module;
GameModule& GetGameModule() { return module; }
}

int main() {
    using namespace mc;
    auto& config = core::Config::Get();
    config.Set("steam", "0");
    config.Set("transport", "udp");
    config.Set("port", "0");
    Coop::Init();
    for (int i = 1; i <= 2; ++i) {
        Coop::Tick(0.016f);
        if (module.starts != i || !module.active || !module.active->IsPrivate() ||
            module.active->Config().gameId.empty() || Coop::GetInfo().phase != Coop::Phase::Idle) return 1;
        if (i == 1) Coop::Leave();
    }
    config.Set("auto_host", "0");
    Coop::Leave();
    Coop::Tick(0.016f);
    if (module.active || module.starts != 2 || module.stops != 2) return 2;
    Coop::Shutdown();
    std::puts("PASS private startup, leave, resume and opt-out");
}
