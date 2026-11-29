#pragma once

#include "caronte/core/types.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace caronte {

// Usuario local creado con el nombre introducido en el primer arranque (RNF-03, RNF-05).
struct User {
    std::string id;
    std::string name;
    std::optional<std::string> email = std::nullopt;
    std::string created_at;
    std::string updated_at;
};

// Cuenta de dinero sin campo 'type' (RF-01, RN-01, RN-04).
struct Account {
    std::string id;
    std::string owner_user_id;
    std::string name;                                    // Obligatorio, no vacio, unico entre activas
    std::string currency = "EUR";
    Cents initial_balance_cents = 0;                     // Opcional al crear, 0 por defecto (RN-01)
    std::optional<std::string> color = std::nullopt;     // Opcional configurable
    std::optional<std::string> icon = std::nullopt;      // Opcional configurable
    std::optional<std::string> notes = std::nullopt;     // Opcional configurable
    bool is_archived = false;                            // Archivado sin perdida de historial (RN-04)
    std::int64_t sync_version = 1;
    std::string created_at;
    std::string updated_at;
    std::optional<std::string> deleted_at = std::nullopt;
};

// Categoria como etiqueta neutra opcional (RN-05, RF-06, RF-07).
struct Category {
    std::string id;
    std::string owner_user_id;
    std::string name;                                    // Neutra: sin tipo ingreso/gasto
    std::optional<std::string> color = std::nullopt;     // Opcional configurable (NULL en iniciales)
    std::optional<std::string> icon = std::nullopt;      // Opcional configurable (NULL en iniciales)
    bool is_archived = false;
    std::int64_t sync_version = 1;
    std::string created_at;
    std::string updated_at;
    std::optional<std::string> deleted_at = std::nullopt;
};

// Movimiento financiero: Ingreso, Gasto o Traspaso (RF-09, RF-10, RN-02, RN-03).
struct Transaction {
    std::string id;
    std::string created_by_user_id;
    TransactionType type = TransactionType::Expense;
    Cents amount_cents = 0;                                        // Siempre > 0; el sentido lo marca 'type'
    std::string currency = "EUR";
    std::string account_id;                                        // Cuenta principal u origen del traspaso
    std::optional<std::string> destination_account_id = std::nullopt; // Solo en TRANSFER
    std::optional<std::string> category_id = std::nullopt;            // Opcional en todos los movimientos
    std::string transaction_date;                                  // YYYY-MM-DD
    std::optional<std::string> note = std::nullopt;
    std::int64_t sync_version = 1;
    std::string created_at;
    std::string updated_at;
    std::optional<std::string> deleted_at = std::nullopt;
};

// Resumen individual de una cuenta: incluye traspasos como entradas/salidas de esa cuenta (RN-02, RF-05).
struct AccountSummary {
    Account account;
    Cents current_balance_cents = 0;
    Cents total_inflows_cents = 0;   // Ingresos + Traspasos recibidos
    Cents total_outflows_cents = 0;  // Gastos + Traspasos enviados
};

// Resumen global de un mes: excluye traspasos entre cuentas propias (RN-02).
struct MonthlyGlobalSummary {
    std::string month;
    Cents total_income_cents = 0;
    Cents total_expense_cents = 0;
    Cents net_balance_cents = 0;
};

// Comparativa del gasto del mes frente a la media de meses anteriores con gasto (RF-15..RF-18).
struct MonthlySpendingComparison {
    std::string month;
    std::optional<std::string> category_id = std::nullopt;        // nullopt -> gasto global del mes
    std::optional<std::string> category_name = std::nullopt;      // nullopt -> gasto global del mes
    Cents spent_cents = 0;
    std::optional<Cents> historical_average_cents = std::nullopt; // nullopt si no hay meses anteriores con gasto
    std::int64_t historical_months_count = 0;                     // Numero de meses previos con gasto (> 0)
    std::optional<Cents> difference_cents = std::nullopt;         // spent - avg (> 0 indica exceso)
    std::optional<double> percentage_of_average = std::nullopt;
    SpendingStatus status = SpendingStatus::NoBaseline;
};

// Filtros combinables y ordenacion para consultar movimientos (RF-13).
struct TransactionFilter {
    std::optional<std::string> from_date = std::nullopt;
    std::optional<std::string> to_date = std::nullopt;
    std::vector<std::string> account_ids = {};                    // Una o varias cuentas
    std::vector<std::string> category_ids = {};                   // Una o varias categorias
    bool only_uncategorized = false;                              // Filtrar movimientos sin categoria
    std::optional<TransactionType> type = std::nullopt;
    std::optional<std::string> search_text = std::nullopt;
    bool include_archived_accounts = true;
    TransactionSortField sort_by = TransactionSortField::Date;
    SortDirection sort_direction = SortDirection::Desc;
};

} // namespace caronte
