#pragma once

#include <cstdint>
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

} // namespace caronte
