#include "caronte/data/caronte_repository.hpp"
#include "caronte/core/time_utils.hpp"
#include "caronte/core/uuid.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <string_view>

namespace caronte {

namespace {

std::string trim(std::string_view sv) {
    std::size_t start = 0;
    while (start < sv.size() && std::isspace(static_cast<unsigned char>(sv[start]))) {
        ++start;
    }
    std::size_t end = sv.size();
    while (end > start && std::isspace(static_cast<unsigned char>(sv[end - 1]))) {
        --end;
    }
    return std::string(sv.substr(start, end - start));
}

// Normaliza a minusculas contemplando caracteres UTF-8 habituales en espanol (RN-05 / RF-08).
std::string fold_spanish_lowercase(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (std::size_t i = 0; i < input.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(input[i]);
        if (c == 0xC3 && i + 1 < input.size()) {
            const unsigned char next = static_cast<unsigned char>(input[i + 1]);
            // Letras mayusculas latinas con tilde/dieresis/enie: 0x80..0x9E -> +0x20
            if ((next >= 0x80 && next <= 0x96) || (next >= 0x98 && next <= 0x9E)) {
                out.push_back(static_cast<char>(0xC3));
                out.push_back(static_cast<char>(next + 0x20));
                ++i;
                continue;
            }
        }
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

Account read_account_row(const Statement& stmt) {
    Account acc;
    acc.id = stmt.column_text(0);
    acc.owner_user_id = stmt.column_text(1);
    acc.name = stmt.column_text(2);
    acc.type = stmt.column_optional_text(3);
    acc.currency = stmt.column_text(4);
    acc.initial_balance_cents = stmt.column_int64(5);
    acc.color = stmt.column_optional_text(6);
    acc.icon = stmt.column_optional_text(7);
    acc.notes = stmt.column_optional_text(8);
    acc.is_archived = stmt.column_int64(9) != 0;
    acc.sync_version = stmt.column_int64(10);
    acc.created_at = stmt.column_text(11);
    acc.updated_at = stmt.column_text(12);
    acc.deleted_at = stmt.column_optional_text(13);
    return acc;
}

Category read_category_row(const Statement& stmt) {
    Category cat;
    cat.id = stmt.column_text(0);
    cat.owner_user_id = stmt.column_text(1);
    cat.name = stmt.column_text(2);
    cat.color = stmt.column_optional_text(3);
    cat.icon = stmt.column_optional_text(4);
    cat.is_archived = stmt.column_int64(5) != 0;
    cat.sync_version = stmt.column_int64(6);
    cat.created_at = stmt.column_text(7);
    cat.updated_at = stmt.column_text(8);
    cat.deleted_at = stmt.column_optional_text(9);
    return cat;
}

Transaction read_transaction_row(const Statement& stmt) {
    Transaction tx;
    tx.id = stmt.column_text(0);
    tx.created_by_user_id = stmt.column_text(1);
    tx.type = transaction_type_from_sql(stmt.column_text(2));
    tx.amount_cents = stmt.column_int64(3);
    tx.currency = stmt.column_text(4);
    tx.account_id = stmt.column_text(5);
    tx.destination_account_id = stmt.column_optional_text(6);
    tx.category_id = stmt.column_optional_text(7);
    tx.transaction_date = stmt.column_text(8);
    tx.note = stmt.column_optional_text(9);
    tx.sync_version = stmt.column_int64(10);
    tx.created_at = stmt.column_text(11);
    tx.updated_at = stmt.column_text(12);
    tx.deleted_at = stmt.column_optional_text(13);
    return tx;
}

Budget read_budget_row(const Statement& stmt) {
    Budget b;
    b.id = stmt.column_text(0);
    b.owner_user_id = stmt.column_text(1);
    b.category_id = stmt.column_optional_text(2);
    b.month = stmt.column_text(3);
    b.limit_cents = stmt.column_int64(4);
    b.sync_version = stmt.column_int64(5);
    b.created_at = stmt.column_text(6);
    b.updated_at = stmt.column_text(7);
    b.deleted_at = stmt.column_optional_text(8);
    return b;
}

} // namespace

CaronteRepository::CaronteRepository(Database& db) : db_(db) {}

// ============================================================
// CUENTAS (RF-01..RF-05, RN-01, RN-04)
// ============================================================

void CaronteRepository::validate_unique_account_name(
    const std::string& trimmed_name,
    const std::optional<std::string>& exclude_id
) {
    const std::string target = fold_spanish_lowercase(trimmed_name);
    const auto active_accounts = list_accounts(false);
    for (const auto& acc : active_accounts) {
        if (exclude_id.has_value() && acc.id == *exclude_id) {
            continue;
        }
        if (fold_spanish_lowercase(trim(acc.name)) == target) {
            throw DomainError("Ya existe una cuenta activa con el nombre: " + trimmed_name);
        }
    }
}

Account CaronteRepository::create_account(const CreateAccountInput& input) {
    const std::string clean_name = trim(input.name);
    if (clean_name.empty()) {
        throw DomainError("El nombre de la cuenta es obligatorio.");
    }
    validate_unique_account_name(clean_name);

    const std::string id = generate_uuid_v4();
    const std::string now = utc_now_iso8601();
    const Cents initial_cents = input.initial_balance_cents.value_or(0); // RN-01: opcional, 0 por defecto

    auto stmt = db_.prepare(R"SQL(
        INSERT INTO accounts (
            id, owner_user_id, name, type, currency, initial_balance_cents,
            color, icon, notes, is_archived, sync_version, created_at, updated_at, deleted_at
        ) VALUES (?1, ?2, ?3, ?4, 'EUR', ?5, ?6, ?7, ?8, 0, 1, ?9, ?10, NULL);
    )SQL");
    stmt.bind_text(1, id);
    stmt.bind_text(2, db_.default_user_id());
    stmt.bind_text(3, clean_name);
    stmt.bind_optional_text(4, input.type);
    stmt.bind_int64(5, initial_cents);
    stmt.bind_optional_text(6, input.color);
    stmt.bind_optional_text(7, input.icon);
    stmt.bind_optional_text(8, input.notes);
    stmt.bind_text(9, now);
    stmt.bind_text(10, now);
    stmt.execute();

    return *find_account_by_id(id);
}

Account CaronteRepository::update_account(const UpdateAccountInput& input) {
    const auto existing = find_account_by_id(input.id);
    if (!existing.has_value()) {
        throw DomainError("Cuenta no encontrada: " + input.id);
    }

    const std::string clean_name = trim(input.name);
    if (clean_name.empty()) {
        throw DomainError("El nombre de la cuenta es obligatorio.");
    }
    if (!existing->is_archived) {
        validate_unique_account_name(clean_name, input.id);
    }

    const std::string now = utc_now_iso8601();
    auto stmt = db_.prepare(R"SQL(
        UPDATE accounts
        SET name = ?1,
            type = ?2,
            initial_balance_cents = ?3,
            color = ?4,
            icon = ?5,
            notes = ?6,
            sync_version = sync_version + 1,
            updated_at = ?7
        WHERE id = ?8 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_text(1, clean_name);
    stmt.bind_optional_text(2, input.type);
    stmt.bind_int64(3, input.initial_balance_cents);
    stmt.bind_optional_text(4, input.color);
    stmt.bind_optional_text(5, input.icon);
    stmt.bind_optional_text(6, input.notes);
    stmt.bind_text(7, now);
    stmt.bind_text(8, input.id);
    stmt.execute();

    return *find_account_by_id(input.id);
}

void CaronteRepository::set_account_archived(const std::string& account_id, bool archived) {
    const auto existing = find_account_by_id(account_id);
    if (!existing.has_value()) {
        throw DomainError("Cuenta no encontrada: " + account_id);
    }
    if (!archived) {
        validate_unique_account_name(trim(existing->name), account_id);
    }

    const std::string now = utc_now_iso8601();
    auto stmt = db_.prepare(R"SQL(
        UPDATE accounts
        SET is_archived = ?1,
            sync_version = sync_version + 1,
            updated_at = ?2
        WHERE id = ?3 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_int64(1, archived ? 1 : 0);
    stmt.bind_text(2, now);
    stmt.bind_text(3, account_id);
    stmt.execute();
}

std::optional<Account> CaronteRepository::find_account_by_id(const std::string& account_id) {
    auto stmt = db_.prepare(R"SQL(
        SELECT id, owner_user_id, name, type, currency, initial_balance_cents,
               color, icon, notes, is_archived, sync_version, created_at, updated_at, deleted_at
        FROM accounts
        WHERE id = ?1 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_text(1, account_id);
    if (!stmt.step()) {
        return std::nullopt;
    }
    return read_account_row(stmt);
}

std::vector<Account> CaronteRepository::list_accounts(bool include_archived) {
    std::string sql = R"SQL(
        SELECT id, owner_user_id, name, type, currency, initial_balance_cents,
               color, icon, notes, is_archived, sync_version, created_at, updated_at, deleted_at
        FROM accounts
        WHERE deleted_at IS NULL
    )SQL";
    if (!include_archived) {
        sql += " AND is_archived = 0";
    }
    sql += " ORDER BY is_archived ASC, name COLLATE NOCASE ASC;";

    auto stmt = db_.prepare(sql);
    std::vector<Account> result;
    while (stmt.step()) {
        result.push_back(read_account_row(stmt));
    }
    return result;
}

Cents CaronteRepository::get_account_balance(const std::string& account_id) {
    const auto acc = find_account_by_id(account_id);
    if (!acc.has_value()) {
        throw DomainError("Cuenta no encontrada: " + account_id);
    }

    // RN-01 + RN-02: ingresos y traspasos recibidos suman; gastos y traspasos enviados restan
    auto stmt = db_.prepare(R"SQL(
        SELECT COALESCE(SUM(
            CASE
                WHEN type = 'INCOME'   AND account_id = ?1             THEN  amount_cents
                WHEN type = 'EXPENSE'  AND account_id = ?1             THEN -amount_cents
                WHEN type = 'TRANSFER' AND destination_account_id = ?1 THEN  amount_cents
                WHEN type = 'TRANSFER' AND account_id = ?1             THEN -amount_cents
                ELSE 0
            END
        ), 0)
        FROM transactions
        WHERE deleted_at IS NULL
          AND (account_id = ?1 OR destination_account_id = ?1);
    )SQL");
    stmt.bind_text(1, account_id);
    stmt.step_required();
    return acc->initial_balance_cents + stmt.column_int64(0);
}

AccountSummary CaronteRepository::get_account_summary(
    const std::string& account_id,
    const std::optional<std::string>& from_date,
    const std::optional<std::string>& to_date
) {
    const auto acc = find_account_by_id(account_id);
    if (!acc.has_value()) {
        throw DomainError("Cuenta no encontrada: " + account_id);
    }
    if (from_date.has_value() && !is_valid_iso_date(*from_date)) {
        throw DomainError("Fecha inicial invalida (use YYYY-MM-DD): " + *from_date);
    }
    if (to_date.has_value() && !is_valid_iso_date(*to_date)) {
        throw DomainError("Fecha final invalida (use YYYY-MM-DD): " + *to_date);
    }

    AccountSummary summary;
    summary.account = *acc;
    summary.current_balance_cents = get_account_balance(account_id);

    // En vista por cuenta, los traspasos SI cuentan como entradas o salidas de la cuenta (RN-02)
    std::string sql = R"SQL(
        SELECT
            COALESCE(SUM(CASE
                WHEN (type = 'INCOME' AND account_id = ?1)
                  OR (type = 'TRANSFER' AND destination_account_id = ?1)
                THEN amount_cents ELSE 0
            END), 0) AS inflows,
            COALESCE(SUM(CASE
                WHEN (type = 'EXPENSE' AND account_id = ?1)
                  OR (type = 'TRANSFER' AND account_id = ?1)
                THEN amount_cents ELSE 0
            END), 0) AS outflows
        FROM transactions
        WHERE deleted_at IS NULL
          AND (account_id = ?1 OR destination_account_id = ?1)
    )SQL";

    int param_index = 2;
    int from_idx = 0;
    int to_idx = 0;
    if (from_date.has_value()) {
        from_idx = param_index++;
        sql += " AND transaction_date >= ?" + std::to_string(from_idx);
    }
    if (to_date.has_value()) {
        to_idx = param_index++;
        sql += " AND transaction_date <= ?" + std::to_string(to_idx);
    }
    sql += ";";

    auto stmt = db_.prepare(sql);
    stmt.bind_text(1, account_id);
    if (from_date.has_value()) stmt.bind_text(from_idx, *from_date);
    if (to_date.has_value()) stmt.bind_text(to_idx, *to_date);
    stmt.step_required();

    summary.total_inflows_cents = stmt.column_int64(0);
    summary.total_outflows_cents = stmt.column_int64(1);
    return summary;
}

Cents CaronteRepository::get_total_net_worth(bool include_archived) {
    Cents total = 0;
    for (const auto& acc : list_accounts(include_archived)) {
        total += get_account_balance(acc.id);
    }
    return total;
}

// ============================================================
// CATEGORIAS (RF-06..RF-08, RN-05)
// ============================================================

void CaronteRepository::validate_unique_category_name(
    const std::string& trimmed_name,
    const std::optional<std::string>& exclude_id
) {
    const std::string target = fold_spanish_lowercase(trimmed_name);
    const auto active_categories = list_categories(false);
    for (const auto& cat : active_categories) {
        if (exclude_id.has_value() && cat.id == *exclude_id) {
            continue;
        }
        if (fold_spanish_lowercase(trim(cat.name)) == target) {
            throw DomainError("Ya existe una categoria activa con el nombre: " + trimmed_name);
        }
    }
}

Category CaronteRepository::create_category(const CreateCategoryInput& input) {
    const std::string clean_name = trim(input.name);
    if (clean_name.empty()) {
        throw DomainError("El nombre de la categoria es obligatorio.");
    }
    validate_unique_category_name(clean_name);

    const std::string id = generate_uuid_v4();
    const std::string now = utc_now_iso8601();

    auto stmt = db_.prepare(R"SQL(
        INSERT INTO categories (
            id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at
        ) VALUES (?1, ?2, ?3, ?4, ?5, 0, 1, ?6, ?7, NULL);
    )SQL");
    stmt.bind_text(1, id);
    stmt.bind_text(2, db_.default_user_id());
    stmt.bind_text(3, clean_name);
    stmt.bind_optional_text(4, input.color);
    stmt.bind_optional_text(5, input.icon);
    stmt.bind_text(6, now);
    stmt.bind_text(7, now);
    stmt.execute();

    auto read = db_.prepare(R"SQL(
        SELECT id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at
        FROM categories WHERE id = ?1;
    )SQL");
    read.bind_text(1, id);
    read.step_required();
    return read_category_row(read);
}

Category CaronteRepository::update_category(const UpdateCategoryInput& input) {
    const std::string clean_name = trim(input.name);
    if (clean_name.empty()) {
        throw DomainError("El nombre de la categoria es obligatorio.");
    }

    auto find_stmt = db_.prepare(R"SQL(
        SELECT id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at
        FROM categories WHERE id = ?1 AND deleted_at IS NULL;
    )SQL");
    find_stmt.bind_text(1, input.id);
    if (!find_stmt.step()) {
        throw DomainError("Categoria no encontrada: " + input.id);
    }
    const Category existing = read_category_row(find_stmt);

    if (!existing.is_archived) {
        validate_unique_category_name(clean_name, input.id);
    }

    const std::string now = utc_now_iso8601();
    auto stmt = db_.prepare(R"SQL(
        UPDATE categories
        SET name = ?1,
            color = ?2,
            icon = ?3,
            sync_version = sync_version + 1,
            updated_at = ?4
        WHERE id = ?5 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_text(1, clean_name);
    stmt.bind_optional_text(2, input.color);
    stmt.bind_optional_text(3, input.icon);
    stmt.bind_text(4, now);
    stmt.bind_text(5, input.id);
    stmt.execute();

    auto read = db_.prepare(R"SQL(
        SELECT id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at
        FROM categories WHERE id = ?1;
    )SQL");
    read.bind_text(1, input.id);
    read.step_required();
    return read_category_row(read);
}

void CaronteRepository::set_category_archived(const std::string& category_id, bool archived) {
    auto find_stmt = db_.prepare(R"SQL(
        SELECT id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at
        FROM categories WHERE id = ?1 AND deleted_at IS NULL;
    )SQL");
    find_stmt.bind_text(1, category_id);
    if (!find_stmt.step()) {
        throw DomainError("Categoria no encontrada: " + category_id);
    }
    const Category existing = read_category_row(find_stmt);
    if (!archived) {
        validate_unique_category_name(trim(existing.name), category_id);
    }

    const std::string now = utc_now_iso8601();
    auto stmt = db_.prepare(R"SQL(
        UPDATE categories
        SET is_archived = ?1,
            sync_version = sync_version + 1,
            updated_at = ?2
        WHERE id = ?3 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_int64(1, archived ? 1 : 0);
    stmt.bind_text(2, now);
    stmt.bind_text(3, category_id);
    stmt.execute();
}

void CaronteRepository::delete_category(
    const std::string& category_id,
    const std::optional<std::string>& reassign_to_category_id
) {
    auto tx = db_.begin_transaction();

    // Comprobar que la categoria existe
    {
        auto check = db_.prepare("SELECT 1 FROM categories WHERE id = ?1 AND deleted_at IS NULL;");
        check.bind_text(1, category_id);
        if (!check.step()) {
            throw DomainError("Categoria no encontrada: " + category_id);
        }
    }

    // Contar movimientos activos que usan esta categoria (RN-05)
    std::int64_t tx_count = 0;
    {
        auto count_stmt = db_.prepare(
            "SELECT COUNT(*) FROM transactions WHERE category_id = ?1 AND deleted_at IS NULL;"
        );
        count_stmt.bind_text(1, category_id);
        count_stmt.step_required();
        tx_count = count_stmt.column_int64(0);
    }

    const std::string now = utc_now_iso8601();

    if (tx_count > 0) {
        if (!reassign_to_category_id.has_value()) {
            throw DomainError(
                "No se puede eliminar la categoria porque tiene movimientos asociados. "
                "Reasigna sus movimientos a otra categoria o archivala (RN-05)."
            );
        }
        if (*reassign_to_category_id == category_id) {
            throw DomainError("La categoria de reasignacion debe ser distinta a la eliminada.");
        }

        auto target_check = db_.prepare(
            "SELECT 1 FROM categories WHERE id = ?1 AND deleted_at IS NULL AND is_archived = 0;"
        );
        target_check.bind_text(1, *reassign_to_category_id);
        if (!target_check.step()) {
            throw DomainError("La categoria de destino para reasignar no existe o esta archivada.");
        }

        auto reassign_stmt = db_.prepare(R"SQL(
            UPDATE transactions
            SET category_id = ?1,
                sync_version = sync_version + 1,
                updated_at = ?2
            WHERE category_id = ?3 AND deleted_at IS NULL;
        )SQL");
        reassign_stmt.bind_text(1, *reassign_to_category_id);
        reassign_stmt.bind_text(2, now);
        reassign_stmt.bind_text(3, category_id);
        reassign_stmt.execute();
    }

    // Borrado logico de presupuestos asociados a la categoria eliminada y de la propia categoria
    {
        auto del_budgets = db_.prepare(R"SQL(
            UPDATE budgets
            SET deleted_at = ?1, sync_version = sync_version + 1, updated_at = ?1
            WHERE category_id = ?2 AND deleted_at IS NULL;
        )SQL");
        del_budgets.bind_text(1, now);
        del_budgets.bind_text(2, category_id);
        del_budgets.execute();
    }
    {
        auto del_cat = db_.prepare(R"SQL(
            UPDATE categories
            SET deleted_at = ?1, sync_version = sync_version + 1, updated_at = ?1
            WHERE id = ?2 AND deleted_at IS NULL;
        )SQL");
        del_cat.bind_text(1, now);
        del_cat.bind_text(2, category_id);
        del_cat.execute();
    }

    tx.commit();
}

std::vector<Category> CaronteRepository::list_categories(bool include_archived) {
    std::string sql = R"SQL(
        SELECT id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at
        FROM categories
        WHERE deleted_at IS NULL
    )SQL";
    if (!include_archived) {
        sql += " AND is_archived = 0";
    }
    sql += " ORDER BY is_archived ASC, name COLLATE NOCASE ASC;";

    auto stmt = db_.prepare(sql);
    std::vector<Category> result;
    while (stmt.step()) {
        result.push_back(read_category_row(stmt));
    }
    return result;
}

// ============================================================
// MOVIMIENTOS (RF-09..RF-13, RN-02, RN-03)
// ============================================================

void CaronteRepository::validate_transaction_fields(
    TransactionType type,
    Cents amount_cents,
    const std::string& account_id,
    const std::optional<std::string>& destination_account_id,
    const std::optional<std::string>& category_id,
    const std::string& transaction_date
) {
    if (amount_cents <= 0) {
        throw DomainError("El importe del movimiento debe ser mayor que cero.");
    }
    if (!is_valid_iso_date(transaction_date)) {
        throw DomainError("La fecha del movimiento debe tener formato valido YYYY-MM-DD.");
    }

    const auto origin = find_account_by_id(account_id);
    if (!origin.has_value()) {
        throw DomainError("La cuenta seleccionada no existe.");
    }
    if (origin->is_archived) {
        throw DomainError("No se pueden registrar movimientos en una cuenta archivada (RN-04).");
    }

    if (type == TransactionType::Transfer) {
        if (!destination_account_id.has_value() || destination_account_id->empty()) {
            throw DomainError("Un traspaso requiere una cuenta destino (RF-10).");
        }
        if (*destination_account_id == account_id) {
            throw DomainError("La cuenta origen y destino de un traspaso deben ser distintas (RF-10).");
        }
        const auto dest = find_account_by_id(*destination_account_id);
        if (!dest.has_value()) {
            throw DomainError("La cuenta destino del traspaso no existe.");
        }
        if (dest->is_archived) {
            throw DomainError("No se pueden realizar traspasos hacia una cuenta archivada (RN-04).");
        }
    } else {
        if (destination_account_id.has_value() && !destination_account_id->empty()) {
            throw DomainError("Solo los traspasos pueden tener cuenta destino.");
        }
    }

    if (category_id.has_value() && !category_id->empty()) {
        auto cat_check = db_.prepare("SELECT 1 FROM categories WHERE id = ?1 AND deleted_at IS NULL;");
        cat_check.bind_text(1, *category_id);
        if (!cat_check.step()) {
            throw DomainError("La categoria seleccionada no existe.");
        }
    }
}

Transaction CaronteRepository::create_transaction(const CreateTransactionInput& input) {
    validate_transaction_fields(
        input.type,
        input.amount_cents,
        input.account_id,
        input.destination_account_id,
        input.category_id,
        input.transaction_date
    );

    const std::string id = generate_uuid_v4();
    const std::string now = utc_now_iso8601();

    auto stmt = db_.prepare(R"SQL(
        INSERT INTO transactions (
            id, created_by_user_id, type, amount_cents, currency,
            account_id, destination_account_id, category_id,
            transaction_date, note, sync_version, created_at, updated_at, deleted_at
        ) VALUES (?1, ?2, ?3, ?4, 'EUR', ?5, ?6, ?7, ?8, ?9, 1, ?10, ?11, NULL);
    )SQL");
    stmt.bind_text(1, id);
    stmt.bind_text(2, db_.default_user_id());
    stmt.bind_text(3, to_sql_string(input.type));
    stmt.bind_int64(4, input.amount_cents);
    stmt.bind_text(5, input.account_id);
    stmt.bind_optional_text(6, input.destination_account_id);
    stmt.bind_optional_text(7, input.category_id);
    stmt.bind_text(8, input.transaction_date);
    stmt.bind_optional_text(9, input.note);
    stmt.bind_text(10, now);
    stmt.bind_text(11, now);
    stmt.execute();

    return *find_transaction_by_id(id);
}

Transaction CaronteRepository::update_transaction(const UpdateTransactionInput& input) {
    if (!find_transaction_by_id(input.id).has_value()) {
        throw DomainError("Movimiento no encontrado: " + input.id);
    }

    validate_transaction_fields(
        input.type,
        input.amount_cents,
        input.account_id,
        input.destination_account_id,
        input.category_id,
        input.transaction_date
    );

    const std::string now = utc_now_iso8601();
    auto stmt = db_.prepare(R"SQL(
        UPDATE transactions
        SET type = ?1,
            amount_cents = ?2,
            account_id = ?3,
            destination_account_id = ?4,
            category_id = ?5,
            transaction_date = ?6,
            note = ?7,
            sync_version = sync_version + 1,
            updated_at = ?8
        WHERE id = ?9 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_text(1, to_sql_string(input.type));
    stmt.bind_int64(2, input.amount_cents);
    stmt.bind_text(3, input.account_id);
    stmt.bind_optional_text(4, input.destination_account_id);
    stmt.bind_optional_text(5, input.category_id);
    stmt.bind_text(6, input.transaction_date);
    stmt.bind_optional_text(7, input.note);
    stmt.bind_text(8, now);
    stmt.bind_text(9, input.id);
    stmt.execute();

    return *find_transaction_by_id(input.id);
}

void CaronteRepository::delete_transaction(const std::string& transaction_id) {
    if (!find_transaction_by_id(transaction_id).has_value()) {
        throw DomainError("Movimiento no encontrado: " + transaction_id);
    }

    // Borrado logico para futura sincronizacion offline-first (RN-03, RNF-04)
    const std::string now = utc_now_iso8601();
    auto stmt = db_.prepare(R"SQL(
        UPDATE transactions
        SET deleted_at = ?1,
            sync_version = sync_version + 1,
            updated_at = ?1
        WHERE id = ?2 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_text(1, now);
    stmt.bind_text(2, transaction_id);
    stmt.execute();
}

std::optional<Transaction> CaronteRepository::find_transaction_by_id(const std::string& transaction_id) {
    auto stmt = db_.prepare(R"SQL(
        SELECT id, created_by_user_id, type, amount_cents, currency,
               account_id, destination_account_id, category_id,
               transaction_date, note, sync_version, created_at, updated_at, deleted_at
        FROM transactions
        WHERE id = ?1 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_text(1, transaction_id);
    if (!stmt.step()) {
        return std::nullopt;
    }
    return read_transaction_row(stmt);
}

std::vector<Transaction> CaronteRepository::list_transactions(const TransactionFilter& filter) {
    std::string sql = R"SQL(
        SELECT t.id, t.created_by_user_id, t.type, t.amount_cents, t.currency,
               t.account_id, t.destination_account_id, t.category_id,
               t.transaction_date, t.note, t.sync_version, t.created_at, t.updated_at, t.deleted_at
        FROM transactions t
        JOIN accounts a ON a.id = t.account_id
        WHERE t.deleted_at IS NULL
    )SQL";

    struct BoundParam {
        int index;
        std::string value;
    };
    std::vector<BoundParam> params;
    int next_idx = 1;

    if (!filter.include_archived_accounts) {
        sql += " AND a.is_archived = 0";
    }
    if (filter.from_date.has_value()) {
        const int idx = next_idx++;
        sql += " AND t.transaction_date >= ?" + std::to_string(idx);
        params.push_back({idx, *filter.from_date});
    }
    if (filter.to_date.has_value()) {
        const int idx = next_idx++;
        sql += " AND t.transaction_date <= ?" + std::to_string(idx);
        params.push_back({idx, *filter.to_date});
    }
    if (filter.account_id.has_value()) {
        const int idx = next_idx++;
        sql += " AND (t.account_id = ?" + std::to_string(idx) +
               " OR t.destination_account_id = ?" + std::to_string(idx) + ")";
        params.push_back({idx, *filter.account_id});
    }
    if (filter.category_id.has_value()) {
        const int idx = next_idx++;
        sql += " AND t.category_id = ?" + std::to_string(idx);
        params.push_back({idx, *filter.category_id});
    }
    if (filter.type.has_value()) {
        const int idx = next_idx++;
        sql += " AND t.type = ?" + std::to_string(idx);
        params.push_back({idx, to_sql_string(*filter.type)});
    }
    if (filter.search_text.has_value() && !filter.search_text->empty()) {
        const int idx = next_idx++;
        sql += " AND LOWER(COALESCE(t.note, '')) LIKE '%' || LOWER(?" + std::to_string(idx) + ") || '%'";
        params.push_back({idx, *filter.search_text});
    }

    sql += " ORDER BY t.transaction_date DESC, t.created_at DESC;";

    auto stmt = db_.prepare(sql);
    for (const auto& p : params) {
        stmt.bind_text(p.index, p.value);
    }

    std::vector<Transaction> result;
    while (stmt.step()) {
        result.push_back(read_transaction_row(stmt));
    }
    return result;
}

// ============================================================
// PRESUPUESTOS Y RESUMENES MENSUALES (RF-15..RF-18, RN-02)
// ============================================================

Budget CaronteRepository::upsert_budget(const UpsertBudgetInput& input) {
    if (!is_valid_iso_month(input.month)) {
        throw DomainError("El mes del presupuesto debe tener formato YYYY-MM.");
    }
    if (input.limit_cents <= 0) {
        throw DomainError("El limite del presupuesto debe ser mayor que cero.");
    }
    if (input.category_id.has_value()) {
        auto cat_check = db_.prepare("SELECT 1 FROM categories WHERE id = ?1 AND deleted_at IS NULL;");
        cat_check.bind_text(1, *input.category_id);
        if (!cat_check.step()) {
            throw DomainError("La categoria del presupuesto no existe.");
        }
    }

    const std::string now = utc_now_iso8601();

    // Comprobar si ya existe un presupuesto activo para ese (mes, categoria/global)
    std::optional<std::string> existing_id;
    if (input.category_id.has_value()) {
        auto find = db_.prepare(
            "SELECT id FROM budgets WHERE month = ?1 AND category_id = ?2 AND deleted_at IS NULL;"
        );
        find.bind_text(1, input.month);
        find.bind_text(2, *input.category_id);
        if (find.step()) existing_id = find.column_text(0);
    } else {
        auto find = db_.prepare(
            "SELECT id FROM budgets WHERE month = ?1 AND category_id IS NULL AND deleted_at IS NULL;"
        );
        find.bind_text(1, input.month);
        if (find.step()) existing_id = find.column_text(0);
    }

    std::string target_id;
    if (existing_id.has_value()) {
        target_id = *existing_id;
        auto upd = db_.prepare(R"SQL(
            UPDATE budgets
            SET limit_cents = ?1,
                sync_version = sync_version + 1,
                updated_at = ?2
            WHERE id = ?3;
        )SQL");
        upd.bind_int64(1, input.limit_cents);
        upd.bind_text(2, now);
        upd.bind_text(3, target_id);
        upd.execute();
    } else {
        target_id = generate_uuid_v4();
        auto ins = db_.prepare(R"SQL(
            INSERT INTO budgets (
                id, owner_user_id, category_id, month, limit_cents, sync_version, created_at, updated_at, deleted_at
            ) VALUES (?1, ?2, ?3, ?4, ?5, 1, ?6, ?7, NULL);
        )SQL");
        ins.bind_text(1, target_id);
        ins.bind_text(2, db_.default_user_id());
        ins.bind_optional_text(3, input.category_id);
        ins.bind_text(4, input.month);
        ins.bind_int64(5, input.limit_cents);
        ins.bind_text(6, now);
        ins.bind_text(7, now);
        ins.execute();
    }

    auto read = db_.prepare(R"SQL(
        SELECT id, owner_user_id, category_id, month, limit_cents, sync_version, created_at, updated_at, deleted_at
        FROM budgets WHERE id = ?1;
    )SQL");
    read.bind_text(1, target_id);
    read.step_required();
    return read_budget_row(read);
}

void CaronteRepository::delete_budget(const std::string& budget_id) {
    const std::string now = utc_now_iso8601();
    auto stmt = db_.prepare(R"SQL(
        UPDATE budgets
        SET deleted_at = ?1,
            sync_version = sync_version + 1,
            updated_at = ?1
        WHERE id = ?2 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_text(1, now);
    stmt.bind_text(2, budget_id);
    stmt.execute();
}

MonthlyGlobalSummary CaronteRepository::get_monthly_global_summary(const std::string& month) {
    if (!is_valid_iso_month(month)) {
        throw DomainError("El mes debe tener formato YYYY-MM.");
    }

    const std::string start_date = month + "-01";
    const std::string end_date = month + "-31"; // Seguro en formato ISO YYYY-MM-DD

    // RN-02: en vista global, los traspasos (TRANSFER) NO cuentan ni como ingreso ni como gasto
    auto stmt = db_.prepare(R"SQL(
        SELECT
            COALESCE(SUM(CASE WHEN type = 'INCOME'  THEN amount_cents ELSE 0 END), 0),
            COALESCE(SUM(CASE WHEN type = 'EXPENSE' THEN amount_cents ELSE 0 END), 0)
        FROM transactions
        WHERE deleted_at IS NULL
          AND transaction_date >= ?1
          AND transaction_date <= ?2;
    )SQL");
    stmt.bind_text(1, start_date);
    stmt.bind_text(2, end_date);
    stmt.step_required();

    MonthlyGlobalSummary summary;
    summary.month = month;
    summary.total_income_cents = stmt.column_int64(0);
    summary.total_expense_cents = stmt.column_int64(1);
    summary.net_balance_cents = summary.total_income_cents - summary.total_expense_cents;
    return summary;
}

std::vector<BudgetProgress> CaronteRepository::get_monthly_budget_progress(const std::string& month) {
    if (!is_valid_iso_month(month)) {
        throw DomainError("El mes debe tener formato YYYY-MM.");
    }

    const std::string start_date = month + "-01";
    const std::string end_date = month + "-31";

    auto stmt = db_.prepare(R"SQL(
        SELECT b.id, b.owner_user_id, b.category_id, b.month, b.limit_cents,
               b.sync_version, b.created_at, b.updated_at, b.deleted_at,
               c.name AS category_name
        FROM budgets b
        LEFT JOIN categories c ON c.id = b.category_id
        WHERE b.deleted_at IS NULL
          AND b.month = ?1
        ORDER BY b.category_id IS NOT NULL ASC, c.name COLLATE NOCASE ASC;
    )SQL");
    stmt.bind_text(1, month);

    std::vector<BudgetProgress> progress_list;
    while (stmt.step()) {
        BudgetProgress item;
        item.budget = read_budget_row(stmt);
        item.category_name = stmt.column_optional_text(9);

        // Sumar unicamente movimientos de tipo EXPENSE (RF-15, RN-02, RN-05)
        if (item.budget.category_id.has_value()) {
            auto spent_stmt = db_.prepare(R"SQL(
                SELECT COALESCE(SUM(amount_cents), 0)
                FROM transactions
                WHERE deleted_at IS NULL
                  AND type = 'EXPENSE'
                  AND category_id = ?1
                  AND transaction_date >= ?2
                  AND transaction_date <= ?3;
            )SQL");
            spent_stmt.bind_text(1, *item.budget.category_id);
            spent_stmt.bind_text(2, start_date);
            spent_stmt.bind_text(3, end_date);
            spent_stmt.step_required();
            item.spent_cents = spent_stmt.column_int64(0);
        } else {
            auto spent_stmt = db_.prepare(R"SQL(
                SELECT COALESCE(SUM(amount_cents), 0)
                FROM transactions
                WHERE deleted_at IS NULL
                  AND type = 'EXPENSE'
                  AND transaction_date >= ?1
                  AND transaction_date <= ?2;
            )SQL");
            spent_stmt.bind_text(1, start_date);
            spent_stmt.bind_text(2, end_date);
            spent_stmt.step_required();
            item.spent_cents = spent_stmt.column_int64(0);
        }

        item.remaining_cents = item.budget.limit_cents - item.spent_cents;
        item.percentage = (static_cast<double>(item.spent_cents) * 100.0) /
                          static_cast<double>(item.budget.limit_cents);

        // Umbrales exactos en enteros (RF-17): > 100 % superado, >= 80 % aviso, < 80 % normal
        if (item.spent_cents > item.budget.limit_cents) {
            item.status = BudgetStatus::Exceeded;
        } else if (item.spent_cents * 100 >= item.budget.limit_cents * 80) {
            item.status = BudgetStatus::Warning;
        } else {
            item.status = BudgetStatus::Normal;
        }

        progress_list.push_back(std::move(item));
    }

    return progress_list;
}

} // namespace caronte
