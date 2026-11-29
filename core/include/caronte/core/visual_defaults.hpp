#pragma once

#include <array>
#include <random>
#include <string>
#include <string_view>

namespace caronte {

// Paleta compartida de colores aleatorios por defecto para cuentas y categorias (RF-01, RF-06, RF-07).
inline constexpr std::array<std::string_view, 10> kDefaultColors{{
    "#2563EB", "#059669", "#D97706", "#DC2626", "#7C3AED",
    "#0891B2", "#DB2777", "#65A30D", "#EA580C", "#4F46E5"
}};

// Catalogo de iconos aleatorios por defecto para categorias (RF-06, RF-07).
inline constexpr std::array<std::string_view, 12> kDefaultCategoryIcons{{
    "tag", "home", "utensils", "wallet", "shopping-bag", "car",
    "heart", "sparkles", "briefcase", "coffee", "gift", "book"
}};

// Catalogo de iconos aleatorios por defecto para cuentas (RF-01).
inline constexpr std::array<std::string_view, 8> kDefaultAccountIcons{{
    "bank", "wallet", "piggy-bank", "credit-card",
    "coins", "landmark", "briefcase", "vault"
}};

template <std::size_t N>
[[nodiscard]] inline std::string pick_random(const std::array<std::string_view, N>& items) {
    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> dist(0, N - 1);
    return std::string(items[dist(rng)]);
}

[[nodiscard]] inline std::string random_default_color() {
    return pick_random(kDefaultColors);
}

[[nodiscard]] inline std::string random_category_icon() {
    return pick_random(kDefaultCategoryIcons);
}

[[nodiscard]] inline std::string random_account_icon() {
    return pick_random(kDefaultAccountIcons);
}

} // namespace caronte
