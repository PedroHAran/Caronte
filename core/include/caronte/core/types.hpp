#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace caronte {

// Importes almacenados siempre en centimos enteros para evitar errores de coma flotante (RN-06).
// Ejemplo: 1.234,56 EUR -> 123456
using Cents = std::int64_t;

enum class TransactionType {
    Income,
    Expense,
    Transfer
};

// Estados visuales de gasto mensual frente a la media de meses anteriores (RF-17).
enum class SpendingStatus {
    NoBaseline, // Sin meses anteriores con gasto para comparar
    Normal,     // < 80 % de la media historica
    Warning,    // >= 80 % y <= 100 % de la media historica
    Exceeded    // > 100 % de la media historica (alerta roja)
};

// Campos y sentidos de ordenacion para el historial de movimientos (RF-13).
enum class TransactionSortField {
    Date,
    Amount
};

enum class SortDirection {
    Desc,
    Asc
};

[[nodiscard]] inline std::string to_sql_string(TransactionType type) {
    switch (type) {
        case TransactionType::Income:   return "INCOME";
        case TransactionType::Expense:  return "EXPENSE";
        case TransactionType::Transfer: return "TRANSFER";
    }
    throw std::invalid_argument("Tipo de movimiento desconocido");
}

[[nodiscard]] inline TransactionType transaction_type_from_sql(std::string_view value) {
    if (value == "INCOME")   return TransactionType::Income;
    if (value == "EXPENSE")  return TransactionType::Expense;
    if (value == "TRANSFER") return TransactionType::Transfer;
    throw std::invalid_argument("Tipo de movimiento SQL invalido: " + std::string(value));
}

// Formatea centimos en formato espanol de Espana: 123456 -> "1.234,56 €" (RN-06).
[[nodiscard]] inline std::string format_eur(Cents amount_cents) {
    const bool negative = amount_cents < 0;
    const std::uint64_t abs_val = negative
        ? static_cast<std::uint64_t>(-(amount_cents + 1)) + 1ULL
        : static_cast<std::uint64_t>(amount_cents);

    const std::uint64_t euros = abs_val / 100ULL;
    const std::uint64_t cents = abs_val % 100ULL;

    std::string euro_str = std::to_string(euros);
    std::string grouped;
    grouped.reserve(euro_str.size() + euro_str.size() / 3);
    const std::size_t len = euro_str.size();
    for (std::size_t i = 0; i < len; ++i) {
        if (i > 0 && (len - i) % 3 == 0) {
            grouped.push_back('.');
        }
        grouped.push_back(euro_str[i]);
    }

    std::string result;
    if (negative) result.push_back('-');
    result += grouped;
    result.push_back(',');
    if (cents < 10) result.push_back('0');
    result += std::to_string(cents);
    result += " €";
    return result;
}

// Formatea centimos para campos de edicion sin simbolo de moneda: 123456 -> "1234,56" (RN-06).
[[nodiscard]] inline std::string format_eur_input(Cents amount_cents) {
    const bool negative = amount_cents < 0;
    const std::uint64_t abs_val = negative
        ? static_cast<std::uint64_t>(-(amount_cents + 1)) + 1ULL
        : static_cast<std::uint64_t>(amount_cents);

    const std::uint64_t euros = abs_val / 100ULL;
    const std::uint64_t cents = abs_val % 100ULL;

    std::string result;
    if (negative) result.push_back('-');
    result += std::to_string(euros);
    result.push_back(',');
    if (cents < 10) result.push_back('0');
    result += std::to_string(cents);
    return result;
}

// Parsea un importe en texto espanol (ej. "1.234,56", "-25,5", "100", "12.50") a centimos enteros
// SIN usar coma flotante (RN-06). Devuelve std::nullopt si el formato es invalido.
[[nodiscard]] inline std::optional<Cents> parse_eur_to_cents(std::string_view raw) {
    std::string s;
    s.reserve(raw.size());
    for (std::size_t i = 0; i < raw.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(raw[i]);
        // Saltar espacios y el simbolo UTF-8 '€' (0xE2 0x82 0xAC)
        if (std::isspace(c)) continue;
        if (c == 0xE2 && i + 2 < raw.size() &&
            static_cast<unsigned char>(raw[i + 1]) == 0x82 &&
            static_cast<unsigned char>(raw[i + 2]) == 0xAC) {
            i += 2;
            continue;
        }
        s.push_back(static_cast<char>(c));
    }

    if (s.empty()) return std::nullopt;

    bool negative = false;
    std::size_t pos = 0;
    if (s[pos] == '-') {
        negative = true;
        ++pos;
    } else if (s[pos] == '+') {
        ++pos;
    }
    if (pos >= s.size()) return std::nullopt;

    std::string body = s.substr(pos);

    const std::size_t comma_count = static_cast<std::size_t>(std::count(body.begin(), body.end(), ','));
    const std::size_t dot_count = static_cast<std::size_t>(std::count(body.begin(), body.end(), '.'));
    if (comma_count > 1) return std::nullopt;

    std::string int_part;
    std::string frac_part;

    if (comma_count == 1) {
        // Coma decimal espanola: los puntos previos son separadores de miles
        const std::size_t comma_pos = body.find(',');
        const std::string left = body.substr(0, comma_pos);
        frac_part = body.substr(comma_pos + 1);
        for (char ch : left) {
            if (ch == '.') continue;
            int_part.push_back(ch);
        }
    } else if (dot_count == 1) {
        const std::size_t dot_pos = body.find('.');
        const std::string left = body.substr(0, dot_pos);
        const std::string right = body.substr(dot_pos + 1);
        if (right.size() == 1 || right.size() == 2) {
            // Interpretado como separador decimal (ej. "12.50")
            int_part = left;
            frac_part = right;
        } else if (right.size() == 3 && !left.empty()) {
            // Interpretado como separador de miles espanol (ej. "1.500")
            int_part = left + right;
        } else {
            return std::nullopt;
        }
    } else if (dot_count > 1) {
        // Varios puntos -> separadores de miles (ej. "1.234.567")
        for (char ch : body) {
            if (ch == '.') continue;
            int_part.push_back(ch);
        }
    } else {
        int_part = body;
    }

    if (int_part.empty() || frac_part.size() > 2) return std::nullopt;

    std::uint64_t euros = 0;
    constexpr std::uint64_t kMaxEuros = static_cast<std::uint64_t>(std::numeric_limits<Cents>::max() / 100 - 1);
    for (char ch : int_part) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) return std::nullopt;
        const std::uint64_t digit = static_cast<std::uint64_t>(ch - '0');
        if (euros > (kMaxEuros - digit) / 10ULL) return std::nullopt;
        euros = euros * 10ULL + digit;
    }

    std::uint64_t cents = 0;
    for (char ch : frac_part) {
        if (!std::isdigit(static_cast<unsigned char>(ch))) return std::nullopt;
        cents = cents * 10ULL + static_cast<std::uint64_t>(ch - '0');
    }
    if (frac_part.size() == 1) {
        cents *= 10ULL;
    }

    const Cents total = static_cast<Cents>(euros * 100ULL + cents);
    return negative ? -total : total;
}

} // namespace caronte
