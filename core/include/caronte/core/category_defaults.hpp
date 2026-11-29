#pragma once

#include <array>
#include <random>
#include <string>
#include <string_view>

namespace caronte {

// Paleta e iconos aleatorios por defecto al crear categorias (RF-06, RF-07).
inline constexpr std::array<std::string_view, 10> kDefaultCategoryColors{{
    "#2563EB", "#059669", "#D97706", "#DC2626", "#7C3AED",
    "#0891B2", "#DB2777", "#65A30D", "#EA580C", "#4F46E5"
}};

inline constexpr std::array<std::string_view, 12> kDefaultCategoryIcons{{
    "tag", "home", "utensils", "wallet", "shopping-bag", "car",
    "heart", "sparkles", "briefcase", "coffee", "gift", "book"
}};

[[nodiscard]] inline std::string random_category_color() {
    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> dist(0, kDefaultCategoryColors.size() - 1);
    return std::string(kDefaultCategoryColors[dist(rng)]);
}

[[nodiscard]] inline std::string random_category_icon() {
    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> dist(0, kDefaultCategoryIcons.size() - 1);
    return std::string(kDefaultCategoryIcons[dist(rng)]);
}

} // namespace caronte
