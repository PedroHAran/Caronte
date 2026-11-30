#pragma once

#include <algorithm>
#include <array>
#include <cctype>
#include <random>
#include <string>
#include <string_view>
#include <vector>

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

namespace detail {

[[nodiscard]] inline std::string normalize_ascii_spanish(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (std::size_t i = 0; i < input.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(input[i]);
        if (c == 0xC3 && i + 1 < input.size()) {
            const unsigned char next = static_cast<unsigned char>(input[i + 1]);
            char mapped = 0;
            switch (next) {
                case 0x80: case 0x81: case 0x82: case 0x83: case 0x84: case 0x85:
                case 0xA0: case 0xA1: case 0xA2: case 0xA3: case 0xA4: case 0xA5:
                    mapped = 'a'; break;
                case 0x88: case 0x89: case 0x8A: case 0x8B:
                case 0xA8: case 0xA9: case 0xAA: case 0xAB:
                    mapped = 'e'; break;
                case 0x8C: case 0x8D: case 0x8E: case 0x8F:
                case 0xAC: case 0xAD: case 0xAE: case 0xAF:
                    mapped = 'i'; break;
                case 0x92: case 0x93: case 0x94: case 0x95: case 0x96:
                case 0xB2: case 0xB3: case 0xB4: case 0xB5: case 0xB6:
                    mapped = 'o'; break;
                case 0x99: case 0x9A: case 0x9B: case 0x9C:
                case 0xB9: case 0xBA: case 0xBB: case 0xBC:
                    mapped = 'u'; break;
                case 0x91: case 0xB1:
                    mapped = 'n'; break;
                default:
                    break;
            }
            if (mapped != 0) {
                out.push_back(mapped);
                ++i;
                continue;
            }
        }
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

[[nodiscard]] inline bool contains_any(std::string_view haystack, std::initializer_list<std::string_view> needles) {
    for (const auto needle : needles) {
        if (haystack.find(needle) != std::string_view::npos) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] inline std::string pick_random_from_vec(const std::vector<std::string_view>& items) {
    thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> dist(0, items.size() - 1);
    return std::string(items[dist(rng)]);
}

} // namespace detail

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

// Selecciona el icono al crear una cuenta segun RF-01:
// 1. Coincidencia con el nombre (priorizando iconos no usados si hay varios candidatos).
// 2. Si no coincide con el nombre, aleatorio priorizando iconos que no esten en uso por cuentas activas.
[[nodiscard]] inline std::string pick_account_icon(
    std::string_view account_name,
    const std::vector<std::string>& used_icons
) {
    const auto is_used = [&used_icons](std::string_view icon) {
        return std::find(used_icons.begin(), used_icons.end(), icon) != used_icons.end();
    };

    const std::string norm = detail::normalize_ascii_spanish(account_name);
    std::vector<std::string_view> matched;

    if (detail::contains_any(norm, {"ahorro", "hucha", "cerdito", "reserva", "emergencia", "colchon"})) {
        matched.push_back("piggy-bank");
    }
    if (detail::contains_any(norm, {"efectivo", "cartera", "monedero", "cash", "bolsillo", "wallet"})) {
        matched.push_back("wallet");
    }
    if (detail::contains_any(norm, {"tarjeta", "credito", "debito", "visa", "mastercard", "card"})) {
        matched.push_back("credit-card");
    }
    if (detail::contains_any(norm, {"moneda", "suelto", "cambio", "cripto", "crypto", "coins"})) {
        matched.push_back("coins");
    }
    if (detail::contains_any(norm, {"nomina", "sueldo", "trabajo", "empresa", "negocio", "autonomo", "freelance", "oficina"})) {
        matched.push_back("briefcase");
    }
    if (detail::contains_any(norm, {"caja", "fuerte", "boveda", "deposito", "inversion", "fondo", "bolsa", "vault"})) {
        matched.push_back("vault");
    }
    if (detail::contains_any(norm, {"banco", "bank", "corriente", "bbva", "santander", "caixa", "ing", "sabadell", "unicaja", "openbank", "revolut", "n26"})) {
        matched.push_back("bank");
        matched.push_back("landmark");
    }

    if (!matched.empty()) {
        std::vector<std::string_view> unused_matched;
        for (const auto icon : matched) {
            if (!is_used(icon)) {
                unused_matched.push_back(icon);
            }
        }
        if (!unused_matched.empty()) {
            return detail::pick_random_from_vec(unused_matched);
        }
        return detail::pick_random_from_vec(matched);
    }

    std::vector<std::string_view> unused_all;
    for (const auto icon : kDefaultAccountIcons) {
        if (!is_used(icon)) {
            unused_all.push_back(icon);
        }
    }
    if (!unused_all.empty()) {
        return detail::pick_random_from_vec(unused_all);
    }

    return random_account_icon();
}

} // namespace caronte
