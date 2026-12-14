#pragma once
#include <algorithm>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <variant>


namespace ll_bstats {

struct SimplePieData {
    using value_type = std::string;
    value_type value{};

    [[nodiscard]] inline bool isEmpty() const { return value.empty(); }
};

struct AdvancedPieData {
    using value_type = std::unordered_map<std::string, int>;
    value_type values{};

    [[nodiscard]] inline bool isEmpty() const { return values.empty(); }
};

struct DrilldownPieData {
    using value_type = std::unordered_map<std::string, std::unordered_map<std::string, int>>;
    value_type values{};

    [[nodiscard]] inline bool isEmpty() const { return values.empty(); }
};

struct SingleLineChartData {
    using value_type = int;
    value_type value{};

    [[nodiscard]] inline bool isEmpty() const { return value == 0; }
};

struct MultiLineChartData {
    using value_type = std::unordered_map<std::string, int>;
    value_type values{};

    [[nodiscard]] inline bool isEmpty() const { return values.empty(); }
};

struct SimpleBarChartData {
    using value_type = std::unordered_map<std::string, int>;
    value_type values{};

    [[nodiscard]] inline bool isEmpty() const { return values.empty(); }
};

struct AdvancedBarChartData {
    // Map<Category, [<Bar 1 Value>, <Bar 2 Value>, ...]>
    using value_type = std::unordered_map<std::string, std::vector<int>>;
    value_type values{};

    [[nodiscard]] inline bool isEmpty() const { return values.empty(); }
};

template <typename T>
concept CustomChartDataAssert = requires(T const& data) {
    typename T::value_type;
    { data.isEmpty() } -> std::convertible_to<bool>;
};
static_assert(CustomChartDataAssert<SimplePieData>);
static_assert(CustomChartDataAssert<AdvancedPieData>);
static_assert(CustomChartDataAssert<DrilldownPieData>);
static_assert(CustomChartDataAssert<SingleLineChartData>);
static_assert(CustomChartDataAssert<MultiLineChartData>);
static_assert(CustomChartDataAssert<SimpleBarChartData>);
static_assert(CustomChartDataAssert<AdvancedBarChartData>);

using CustomChartDataVariant = std::variant<
    std::monostate,
    SimplePieData,
    AdvancedPieData,
    DrilldownPieData,
    SingleLineChartData,
    MultiLineChartData,
    SimpleBarChartData,
    AdvancedBarChartData>;

struct CustomChart {
    std::string            chartId{};
    CustomChartDataVariant data{};

    template <typename T>
    [[nodiscard]] inline bool hold() const {
        return std::holds_alternative<T>(data);
    }
    template <typename T>
    [[nodiscard]] inline T& get() {
        return std::get<T>(data);
    }
    template <typename T>
    [[nodiscard]] inline T const& get() const {
        return std::get<T>(data);
    }

    [[nodiscard]] inline bool isEmpty() const {
        if (chartId.empty() || hold<std::monostate>()) {
            return true;
        }
        return std::visit(
            [](auto const& data) {
                using type = std::remove_cvref_t<decltype(data)>;
                if constexpr (CustomChartDataAssert<type>) {
                    return data.isEmpty(); // chart
                } else {
                    // monostate
                    static_assert(std::is_same_v<type, std::monostate>, "Unexpected chart type");
                    return true;
                }
            },
            data
        );
    }

    template <typename T>
    [[nodiscard]] inline static CustomChart create(std::string const& chartId, T::value_type data) {
        auto chart    = CustomChart{};
        chart.chartId = chartId;
        chart.data    = T{std::move(data)};
        return chart;
    }
};

using CustomCharts = std::vector<CustomChart>;

} // namespace ll_bstats


#include "ll/api/reflection/Serialization.h"
#include "ll/api/reflection/Serializer.h"
#include "nlohmann/json.hpp"

template <>
struct ll::reflection::Serializer<ll_bstats::CustomChart> {
    template <typename J = nlohmann::json, typename F>
    static ll::Expected<J> serialize(ll_bstats::CustomChart const& value, F const&) {
        if (value.isEmpty()) {
            return nullptr; // If the data is null we don't send the chart.
        }
        auto dataJson = ll::reflection::serialize<J>(value.data);
        if (!dataJson) {
            return ll::forwardError(dataJson.error());
        }
        return J{
            {"chartId", value.chartId       },
            {"data",    std::move(*dataJson)}
        };
    }
};