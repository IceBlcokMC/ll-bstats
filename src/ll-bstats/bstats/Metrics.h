#pragma once
#include "BukkitProtocolPayload.h"
#include "ll-bstats/bstats/Charts.h"
#include <algorithm>
#include <functional>
#include <unordered_map>

#include "nlohmann/json.hpp"
#include "nlohmann/json_fwd.hpp"

#include "ll/api/reflection/Serialization.h"

namespace ll_bstats::bukkit {

class Metrics {
protected:
    BukkitProtocolPayload payload{};

    using CustomChartUpdater = std::function<void(CustomChart& chart)>;
    std::unordered_map<std::string, CustomChartUpdater> updaters{};

public:
    inline static constexpr std::string_view kApiEndpoint = "https://bstats.org/api/v2/data/bukkit";

    inline explicit Metrics(std::string_view serverUUID, int pluginId, std::string_view pluginVersion)
    : payload(BukkitProtocolPayload::create(serverUUID, pluginId, pluginVersion)) {}

    [[nodiscard]] inline std::string const& getServerUUID() const { return payload.serverUUID; }

    [[nodiscard]] inline int getPluginId() const { return payload.service.id; }

    [[nodiscard]] inline std::string&       getPluginVersion() { return payload.service.pluginVersion.value(); }
    [[nodiscard]] inline std::string const& getPluginVersion() const { return payload.service.pluginVersion.value(); }

    inline void setPluginVersion(std::string_view version) { payload.service.pluginVersion = version; }

    [[nodiscard]] inline std::optional<std::string>&       getOsName() { return payload.osName; }
    [[nodiscard]] inline std::optional<std::string> const& getOsName() const { return payload.osName; }

    inline void setOsName(std::optional<std::string> name) { payload.osName = std::move(name); }

    [[nodiscard]] inline std::optional<std::string>&       getOsVersion() { return payload.osVersion; }
    [[nodiscard]] inline std::optional<std::string> const& getOsVersion() const { return payload.osVersion; }

    inline void setOsVersion(std::optional<std::string> version) { payload.osVersion = std::move(version); }

    [[nodiscard]] inline std::optional<std::string>&       getOsArch() { return payload.osArch; }
    [[nodiscard]] inline std::optional<std::string> const& getOsArch() const { return payload.osArch; }

    inline void setOsArch(std::optional<std::string> arch) { payload.osArch = std::move(arch); }

    [[nodiscard]] inline std::optional<int> getCoreCount() const { return payload.coreCount; }

    inline void setCoreCount(std::optional<int> count) { payload.coreCount = count; }

    [[nodiscard]] inline std::optional<int> getOnlineMode() const { return payload.onlineMode; }

    inline void setOnlineMode(std::optional<int> mode) { payload.onlineMode = mode; }

    [[nodiscard]] inline std::optional<std::string>&       getMinecraftVersion() { return payload.bukkitVersion; }
    [[nodiscard]] inline std::optional<std::string> const& getMinecraftVersion() const { return payload.bukkitVersion; }

    inline void setMinecraftVersion(std::optional<std::string> version) { payload.bukkitVersion = std::move(version); }

    [[nodiscard]] inline std::optional<int> getPlayerAmount() const { return payload.playerAmount; }

    inline void setPlayerAmount(std::optional<int> amount) { payload.playerAmount = amount; }

    // Custom Charts
    [[nodiscard]] inline CustomCharts&       getCustomCharts() { return payload.service.customCharts; }
    [[nodiscard]] inline CustomCharts const& getCustomCharts() const { return payload.service.customCharts; }

    template <typename T>
    inline void addCustomChart(std::string const& chartId, T::value_type value, CustomChartUpdater updater) {
        auto chart = CustomChart::create<T>(chartId, std::move(value));
        payload.service.customCharts.emplace_back(std::move(chart));
        if (updater) {
            updaters.emplace(chartId, std::move(updater));
        }
    }
    template <typename T>
    inline void addCustomChart(std::string_view chartId, T::value_type value, CustomChartUpdater updater) {
        addCustomChart<T>(std::string{chartId}, std::move(value), std::move(updater));
    }

    [[nodiscard]] inline CustomChart* getCustomChart(std::string_view chartId) {
        auto iter = std::find_if(
            payload.service.customCharts.begin(),
            payload.service.customCharts.end(),
            [&chartId](CustomChart const& chart) { return chart.chartId == chartId; }
        );
        if (iter != payload.service.customCharts.end()) {
            return &*iter;
        }
        return nullptr;
    };

protected:
    inline void dispatchChartUpdater() {
        for (auto& chart : getCustomCharts()) {
            auto updater = updaters.find(chart.chartId);
            if (updater != updaters.end()) {
                updater->second(chart);
            }
        }
    }

    inline auto getRequestObject() const {
        auto expected = ll::reflection::serialize<nlohmann::json>(payload);
        if (!expected.has_value()) {
            return expected;
        }
        // only non-null custom charts are sent
        auto& json = expected.value();
        if (auto& charts = json["service"]["customCharts"]; charts.is_array()) {
            nlohmann::json filtered = nlohmann::json::array();
            for (auto& item : charts) {
                if (!item.is_null()) {
                    filtered.push_back(std::move(item));
                }
            }
            charts = std::move(filtered);
        }
        return expected;
    }
};


} // namespace ll_bstats::bukkit