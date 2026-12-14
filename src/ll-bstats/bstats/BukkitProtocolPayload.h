#pragma once
#include <optional>
#include <string>
#include <type_traits>

#include "Charts.h"

namespace ll_bstats::bukkit {

struct BukkitProtocolPayload {
    std::string serverUUID{}; // UUID of the server (required)
    struct Service {
        int                        id{};            // plugin id (required)
        CustomCharts               customCharts{};  // Custom charts
        std::optional<std::string> pluginVersion{}; // Plugin version (mapping to 'pluginVersion')
    } service;

    std::optional<std::string> osArch{};       // Operating system architecture (mapping to 'osArch')
    std::optional<int>         coreCount{};    // Number of CPU cores (mapping to 'coreCount')
    std::optional<int>         onlineMode{};   // 1: online, 0: offline (mapping to 'onlineMode')
    std::optional<int>         playerAmount{}; // Number of online players (mapping to 'players')

    std::optional<std::string> bukkitVersion{}; // Bukkit version (mapping to 'minecraftVersion')

    // Special fields, parsed to OS
    // (due to the special behavior of the bstats backend, these two fields need to exist together)
    std::optional<std::string> osName{};    // Operating system name (Hard coding)
    std::optional<std::string> osVersion{}; // Operating system version

    // Useless field (relative to Bedrock)
    [[deprecated]] std::optional<std::string> bukkitName{};  // Bukkit name (Hard coding) (mapping to 'serverSoftware')
    [[deprecated]] std::optional<std::string> javaVersion{}; // Java version

    [[nodiscard]] inline static BukkitProtocolPayload
    create(std::string_view serverUUID, int pluginId, std::string_view pluginVersion) noexcept {
        BukkitProtocolPayload payload{};
        payload.serverUUID            = serverUUID;
        payload.service.id            = pluginId;
        payload.service.pluginVersion = pluginVersion;
        return payload;
    }
};

static_assert(std::is_aggregate_v<BukkitProtocolPayload>);

inline constexpr std::string_view kServersChartId          = "servers";
inline constexpr std::string_view kPlayersChartId          = "players";
inline constexpr std::string_view kOnlineModeChartId       = "onlineMode";
inline constexpr std::string_view kMinecraftVersionChartId = "minecraftVersion";
inline constexpr std::string_view kServerSoftwareChartId   = "serverSoftware";
inline constexpr std::string_view kPluginVersionChartId    = "pluginVersion";
inline constexpr std::string_view kCoreCountChartId        = "coreCount";
inline constexpr std::string_view kOsArchChartId           = "osArch";
inline constexpr std::string_view kOsChartId               = "os";
inline constexpr std::string_view kLocationChartId         = "location";
inline constexpr std::string_view kJavaVersionChartId      = "javaVersion";
inline constexpr std::string_view kLocationMapChartId      = "locationMap";

} // namespace ll_bstats::bukkit