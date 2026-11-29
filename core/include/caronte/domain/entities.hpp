#pragma once

#include "caronte/core/types.hpp"

#include <cstdint>
#include <optional>
#include <string>

namespace caronte {

struct User {
    std::string id;
    std::string name;
    std::optional<std::string> email;
    std::string created_at;
    std::string updated_at;
};

struct Account {
    std::string id;
    std::string owner_user_id;
    std::string name;
    std::optional<std::string> type;
    std::string currency = "EUR";
    Cents initial_balance_cents = 0; // Opcional al crear, 0 por defecto (RN-01)
    std::optional<std::string> color;
    std::optional<std::string> icon;
    std::optional<std::string> notes;
    bool is_archived = false;        // Archivado sin perdida de historial (RN-04)
    std::int64_t sync_version = 1;
    std::string created_at;
    std::string updated_at;
    std::optional<std::string> deleted_at;
};

struct Category {
    std::string id;
    std::string owner_user_id;
    std::string name;                // Neutra: sin tipo ingreso/gasto (RN-05)
    std::optional<std::string> color;
    std::optional<std::string> icon;
    bool is_archived = false;
    std::int64_t sync_version = 1;
    std::string created_at;
    std::string updated_at;
    std::optional<std::string> deleted_at;
};

struct Transaction {
    std::string id;
    std::string created_by_user_id;
    TransactionType type = TransactionType::Expense;
    Cents amount_cents = 0;          // Siempre > 0; el sentido lo marca 'type'
    std::string currency = "EUR";
    std::string account_id;          // Cuenta principal u origen del traspaso
    std::optional<std::string> destination_account_id; // Solo en TRANSFER
    std::optional<std::string> category_id;            // Opcional en TRANSFER
    std::string transaction_date;    // YYYY-MM-DD
    std::optional<std::string> note;
    std::int64_t sync_version = 1;
    std::string created_at;
    std::string updated_at;
    std::optional<std::string> deleted_at;
};

struct Budget {
    std::string id;
    std::string owner_user_id;
    std::optional<std::string> category_id; // nullopt = presupuesto global del mes
    std::string month;                      // YYYY-MM
    Cents limit_cents = 0;
    std::int64_t sync_version = 1;
    std::string created_at;
    std::string updated_at;
    std::optional<std::string> deleted_at;
};

// Resumen individual de una cuenta: incluye traspasos como entradas/salidas de esa cuenta (RN-02).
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

// Progreso de un presupuesto mensual (RF-15..RF-17).
struct BudgetProgress {
    Budget budget;
    std::optional<std::string> category_name;
    Cents spent_cents = 0;
    Cents remaining_cents = 0;
    double percentage = 0.0;
    BudgetStatus status = BudgetStatus::Normal;
};

// Filtros combinables para consultar movimientos (RF-13).
struct TransactionFilter {
    std::optional<std::string> from_date = std::nullopt;
    std::optional<std::string> to_date = std::nullopt;
    std::optional<std::string> account_id = std::nullopt;
    std::optional<std::string> category_id = std::nullopt;
    std::optional<TransactionType> type = std::nullopt;
    std::optional<std::string> search_text = std::nullopt;
    bool include_archived_accounts = true;
};

} // namespace caronte
