#pragma once

#include "caronte/data/database.hpp"
#include "caronte/domain/entities.hpp"

#include <optional>
#include <string>
#include <vector>

namespace caronte {

// Excepcion especifica para violaciones de reglas de negocio (RN-01..RN-06).
class DomainError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct CreateAccountInput {
    std::string name;
    std::optional<std::string> type = std::nullopt;
    std::optional<Cents> initial_balance_cents = std::nullopt; // Opcional (RN-01): nullopt -> 0
    std::optional<std::string> color = std::nullopt;
    std::optional<std::string> icon = std::nullopt;
    std::optional<std::string> notes = std::nullopt;
};

struct UpdateAccountInput {
    std::string id;
    std::string name;
    std::optional<std::string> type = std::nullopt;
    Cents initial_balance_cents = 0;
    std::optional<std::string> color = std::nullopt;
    std::optional<std::string> icon = std::nullopt;
    std::optional<std::string> notes = std::nullopt;
};

struct CreateCategoryInput {
    std::string name; // Neutra: sin tipo ingreso/gasto (RN-05)
    std::optional<std::string> color = std::nullopt;
    std::optional<std::string> icon = std::nullopt;
};

struct UpdateCategoryInput {
    std::string id;
    std::string name;
    std::optional<std::string> color = std::nullopt;
    std::optional<std::string> icon = std::nullopt;
};

struct CreateTransactionInput {
    TransactionType type = TransactionType::Expense;
    Cents amount_cents = 0; // Siempre > 0
    std::string account_id;
    std::optional<std::string> destination_account_id = std::nullopt; // Obligatorio si type == Transfer
    std::optional<std::string> category_id = std::nullopt;
    std::string transaction_date; // YYYY-MM-DD
    std::optional<std::string> note = std::nullopt;
};

struct UpdateTransactionInput {
    std::string id;
    TransactionType type = TransactionType::Expense;
    Cents amount_cents = 0;
    std::string account_id;
    std::optional<std::string> destination_account_id = std::nullopt;
    std::optional<std::string> category_id = std::nullopt;
    std::string transaction_date;
    std::optional<std::string> note = std::nullopt;
};

struct UpsertBudgetInput {
    std::optional<std::string> category_id = std::nullopt; // nullopt -> presupuesto global mensual
    std::string month;                                     // YYYY-MM
    Cents limit_cents = 0;
};

class CaronteRepository {
public:
    explicit CaronteRepository(Database& db);

    // --- Cuentas (RF-01..RF-05, RN-01, RN-04) ---
    Account create_account(const CreateAccountInput& input);
    Account update_account(const UpdateAccountInput& input);
    void set_account_archived(const std::string& account_id, bool archived);
    [[nodiscard]] std::optional<Account> find_account_by_id(const std::string& account_id);
    [[nodiscard]] std::vector<Account> list_accounts(bool include_archived = false);
    [[nodiscard]] Cents get_account_balance(const std::string& account_id);
    [[nodiscard]] AccountSummary get_account_summary(
        const std::string& account_id,
        const std::optional<std::string>& from_date = std::nullopt,
        const std::optional<std::string>& to_date = std::nullopt
    );
    [[nodiscard]] Cents get_total_net_worth(bool include_archived = false);

    // --- Categorias (RF-06..RF-08, RN-05) ---
    Category create_category(const CreateCategoryInput& input);
    Category update_category(const UpdateCategoryInput& input);
    void set_category_archived(const std::string& category_id, bool archived);
    // Elimina logicamente la categoria; si tiene movimientos asociados exige reassign_to_category_id (RN-05).
    void delete_category(
        const std::string& category_id,
        const std::optional<std::string>& reassign_to_category_id = std::nullopt
    );
    [[nodiscard]] std::vector<Category> list_categories(bool include_archived = false);

    // --- Movimientos (RF-09..RF-13, RN-02, RN-03) ---
    Transaction create_transaction(const CreateTransactionInput& input);
    Transaction update_transaction(const UpdateTransactionInput& input);
    void delete_transaction(const std::string& transaction_id);
    [[nodiscard]] std::optional<Transaction> find_transaction_by_id(const std::string& transaction_id);
    [[nodiscard]] std::vector<Transaction> list_transactions(const TransactionFilter& filter = {});

    // --- Presupuestos y resumenes mensuales (RF-15..RF-18, RN-02) ---
    Budget upsert_budget(const UpsertBudgetInput& input);
    void delete_budget(const std::string& budget_id);
    [[nodiscard]] MonthlyGlobalSummary get_monthly_global_summary(const std::string& month);
    [[nodiscard]] std::vector<BudgetProgress> get_monthly_budget_progress(const std::string& month);

private:
    void validate_unique_account_name(const std::string& trimmed_name, const std::optional<std::string>& exclude_id = std::nullopt);
    void validate_unique_category_name(const std::string& trimmed_name, const std::optional<std::string>& exclude_id = std::nullopt);
    void validate_transaction_fields(
        TransactionType type,
        Cents amount_cents,
        const std::string& account_id,
        const std::optional<std::string>& destination_account_id,
        const std::optional<std::string>& category_id,
        const std::string& transaction_date
    );

    Database& db_;
};

} // namespace caronte
