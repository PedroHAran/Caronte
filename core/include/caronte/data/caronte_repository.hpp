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
    std::string name;                                         // Obligatorio, no vacio (RF-01)
    std::optional<Cents> initial_balance_cents = std::nullopt; // Opcional (RN-01): nullopt -> 0
    std::optional<std::string> color = std::nullopt;          // Opcional configurable
    std::optional<std::string> icon = std::nullopt;           // Opcional configurable
    std::optional<std::string> notes = std::nullopt;          // Opcional configurable
};

// RF-02: el saldo inicial fijado al crear la cuenta es inmutable y no forma parte de UpdateAccountInput.
struct UpdateAccountInput {
    std::string id;
    std::string name;
    std::optional<std::string> color = std::nullopt;
    std::optional<std::string> icon = std::nullopt;
    std::optional<std::string> notes = std::nullopt;
};

struct CreateCategoryInput {
    std::string name;                                         // Etiqueta neutra (RN-05, RF-07)
    std::optional<std::string> color = std::nullopt;          // Opcional configurable
    std::optional<std::string> icon = std::nullopt;           // Opcional configurable
};

struct UpdateCategoryInput {
    std::string id;
    std::string name;
    std::optional<std::string> color = std::nullopt;
    std::optional<std::string> icon = std::nullopt;
};

struct CreateTransactionInput {
    TransactionType type = TransactionType::Expense;
    Cents amount_cents = 0;                                           // Siempre > 0
    std::string account_id;
    std::optional<std::string> destination_account_id = std::nullopt; // Obligatorio si type == Transfer
    std::optional<std::string> category_id = std::nullopt;            // Opcional en todos (RF-09, RF-10)
    std::string transaction_date;                                     // YYYY-MM-DD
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
    // Patrimonio total opcional: suma EXCLUSIVAMENTE las cuentas activas (RF-04, RN-04).
    [[nodiscard]] Cents get_active_net_worth();

    // --- Categorias (RF-06..RF-08, RN-05) ---
    Category create_category(const CreateCategoryInput& input);
    Category update_category(const UpdateCategoryInput& input);
    void set_category_archived(const std::string& category_id, bool archived);
    // Elimina logicamente la categoria: todos sus movimientos permanecen intactos y pasan a "sin categoria" (RN-05).
    void delete_category(const std::string& category_id);
    [[nodiscard]] std::vector<Category> list_categories(bool include_archived = false);

    // --- Movimientos (RF-09..RF-13, RN-02, RN-03) ---
    Transaction create_transaction(const CreateTransactionInput& input);
    Transaction update_transaction(const UpdateTransactionInput& input);
    void delete_transaction(const std::string& transaction_id);
    [[nodiscard]] std::optional<Transaction> find_transaction_by_id(const std::string& transaction_id);
    [[nodiscard]] std::vector<Transaction> list_transactions(const TransactionFilter& filter = {});

    // --- Control mensual y media historica (RF-15..RF-18, RN-02) ---
    [[nodiscard]] MonthlyGlobalSummary get_monthly_global_summary(const std::string& month);
    [[nodiscard]] std::vector<MonthlySpendingComparison> get_monthly_spending_comparisons(const std::string& month);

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
