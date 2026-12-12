#pragma once
#include <string>
#include <type_traits>
#include <unordered_map>
#include <variant>


namespace ll_bstats {

struct SimplePieData {
    using value_type = std::string;
    value_type value;
};

struct AdvancedPieData {
    using value_type = std::unordered_map<std::string, int>;
    value_type values;
};

struct DrilldownPieData {
    using value_type = std::unordered_map<std::string, std::unordered_map<std::string, int>>;
    value_type values;
};

struct SingleLineChartData {
    using value_type = int;
    value_type value;
};

struct MultiLineChartData {
    using value_type = std::unordered_map<std::string, int>;
    value_type values;
};

struct SimpleBarChartData {
    using value_type = std::unordered_map<std::string, int>;
    value_type values;
};

struct AdvancedBarChartData {
    // Map<Category, [<Bar 1 Value>, <Bar 2 Value>, ...]>
    using value_type = std::unordered_map<std::string, std::vector<int>>;
    value_type values;
};

using CustomChartDataVariant = std::variant<
    SimplePieData,
    AdvancedPieData,
    DrilldownPieData,
    SingleLineChartData,
    MultiLineChartData,
    SimpleBarChartData,
    AdvancedBarChartData>;

struct CustomChart {
    std::string            chartId;
    CustomChartDataVariant data;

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
};

using CustomCharts = std::vector<CustomChart>;

} // namespace ll_bstats