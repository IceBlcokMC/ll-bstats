#include "Telemetry.h"
#include "ll-bstats/bstats/Metrics.h"

#include "ll/api/Versions.h"
#include "ll/api/coro/ConditionVariable.h"
#include "ll/api/coro/CoroTask.h"
#include "ll/api/io/FileUtils.h"
#include "ll/api/mod/Mod.h"
#include "ll/api/reflection/Serialization.h"
#include "ll/api/service/Bedrock.h"
#include "ll/api/thread/ThreadPoolExecutor.h"
#include "ll/api/utils/RandomUtils.h"
#include "ll/api/utils/SystemUtils.h"


#include "mc/common/BuildInfo.h"
#include "mc/common/Common.h"
#include "mc/platform/UUID.h"
#include "mc/server/PropertiesSettings.h"
#include "mc/world/actor/player/Player.h"
#include "mc/world/level/Level.h"

#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"

#include "cpr/api.h"
#include "cpr/body.h"
#include "cpr/cpr.h"
#include "cpr/cprtypes.h"

#include <atomic>
#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <string_view>


namespace ll_bstats {

Telemetry::Telemetry(int pluginId, std::string const& pluginVersion)
: bukkit::Metrics(getServerUUID(), pluginId, pluginVersion) {}
Telemetry::~Telemetry() { shutdown(); };

std::string const& Telemetry::getServiceUUID() {
    static std::optional<std::string> uuid;
    if (!uuid) {
        auto path = ll::mod::getModsRoot() / u8"ll_bstats_telemetry_uuid";
        if (auto storedUid = ll::file_utils::readFile(path)) {
            uuid = *storedUid;
        } else {
            auto newUUID = mce::UUID::random().asString();
            ll::file_utils::writeFile(path, newUUID);
            uuid = newUUID;
        }
    }
    return uuid.value();
}

void Telemetry::initConstant() {
    setOsArch("amd64");
    setCoreCount(std::thread::hardware_concurrency());
    setOsName(ll::sys_utils::isWine() ? "Linux" : "Windows");
    setOsVersion(ll::sys_utils::getSystemVersion().to_string());
    setMinecraftVersion(ll::getGameVersion().to_string());

#ifdef LL_PLAT_S
    setOnlineMode(ll::service::getPropertiesSettings().value().mIsOnlineMode);
#elif LL_PLAT_C
    setOnlineMode(true); // TODO: get online mode from config
#endif
}

void Telemetry::collect() {
    setPlayerAmount(
        ll::service::getLevel().transform([](auto& level) { return level.getActivePlayerCount(); }).value_or(0)
    );
}

bool Telemetry::isRunning() const { return isRunning_.load(); }

void Telemetry::submit() {
    try {
        collect();

        auto body = ll::reflection::serialize<nlohmann::json>(payload);
        if (!body.has_value()) {
            return;
        }
        auto bodyStr = body.value().dump();

        cpr::Post(
            cpr::Url{
                kApiEndpoint
        },
            cpr::Body{bodyStr},
            cpr::Header{
                {"Accept", "application/json"},
                {"Content-Type", "application/json"},
                {"User-Agent", "Metrics-Service/1"}
            }
        );
    } catch (...) {}
}

void Telemetry::launch(ll::thread::ThreadPoolExecutor& executor) {
    if (isRunning_.exchange(true)) {
        return; // 之前已是 true，说明已启动过
    }

    initConstant();

    if (quit == nullptr || cv == nullptr) {
        quit = std::make_shared<std::atomic<bool>>(false);
        cv   = std::make_shared<ll::coro::ConditionVariable>();
    } else {
        quit->store(false);
    }

    ll::coro::keepThis([sleep = cv, quit = quit, this]() -> ll::coro::CoroTask<> {
        co_await sleep->waitFor(std::chrono::minutes{1} * ll::random_utils::rand(3.0, 6.0));
        if (!quit->load()) {
            submit();
        }
        co_await sleep->waitFor(std::chrono::minutes{1} * ll::random_utils::rand(1.0, 30.0));
        if (!quit->load()) {
            submit();
        }
        while (!quit->load()) {
            co_await sleep->waitFor(std::chrono::minutes{30});
            if (quit->load()) {
                break;
            }
            submit();
        }
        co_return;
    }).launch(executor, [this](auto) { isRunning_.store(false); });
}

void Telemetry::shutdown() {
    quit->store(true);
    cv->notifyAll(true);
}

} // namespace ll_bstats