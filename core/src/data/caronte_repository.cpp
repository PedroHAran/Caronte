#include "caronte/data/caronte_repository.hpp"
#include "caronte/core/time_utils.hpp"
#include "caronte/core/uuid.hpp"
#include "caronte/core/visual_defaults.hpp"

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
    acc.currency = stmt.column_text(3);
    acc.initial_balance_cents = stmt.column_int64(4);
    acc.color = stmt.column_optional_text(5);
    acc.icon = stmt.column_optional_text(6);
    acc.notes = stmt.column_optional_text(7);
    acc.is_archived = stmt.column_int64(8) != 0;
    acc.sync_version = stmt.column_int64(9);
    acc.created_at = stmt.column_text(10);
    acc.updated_at = stmt.column_text(11);
    acc.deleted_at = stmt.column_optional_text(12);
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

// Calcula estado visual y diferencias frente a la media historica (RF-16, RF-17).
MonthlySpendingComparison build_spending_comparison(
    const std::string& month,
    const std::optional<std::string>& category_id,
    const std::optional<std::string>& category_name,
    Cents spent_cents,
    std::int64_t historical_months_count,
    Cents historical_total_cents
) {
    MonthlySpendingComparison comp;
    comp.month = month;
    comp.category_id = category_id;
    comp.category_name = category_name;
    comp.spent_cents = spent_cents;
    comp.historical_months_count = historical_months_count;

    if (historical_months_count <= 0 || historical_total_cents <= 0) {
        comp.status = SpendingStatus::NoBaseline;
        return comp;
    }

    // Division entera redondeada al centimo mas cercano (RN-06)
    const Cents avg_cents = (historical_total_cents + historical_months_count / 2) / historical_months_count;
    comp.historical_average_cents = avg_cents;
    comp.difference_cents = spent_cents - avg_cents;
    comp.percentage_of_average = (static_cast<double>(spent_cents) * 100.0) / static_cast<double>(avg_cents);

    // 4 estados exactos (RF-17): > 100 % Exceeded, >= 80 % Warning, < 80 % Normal
    if (spent_cents > avg_cents) {
        comp.status = SpendingStatus::Exceeded;
    } else if (spent_cents * 100 >= avg_cents * 80) {
        comp.status = SpendingStatus::Warning;
    } else {
        comp.status = SpendingStatus::Normal;
    }

    return comp;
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
        throw DomainError("El nombre de la cuenta es obligatorio (RF-01).");
    }
    validate_unique_account_name(clean_name);

    const std::string id = generate_uuid_v4();
    const std::string now = utc_now_iso8601();
    const Cents initial_cents = input.initial_balance_cents.value_or(0); // RN-01: opcional, 0 por defecto

    // RF-01: color aleatorio; icono por coincidencia de nombre y priorizando iconos no usados
    const std::string resolved_color =
        (input.color.has_value() && !trim(*input.color).empty())
            ? trim(*input.color)
            : random_default_color();

    std::string resolved_icon;
    if (input.icon.has_value() && !trim(*input.icon).empty()) {
        resolved_icon = trim(*input.icon);
    } else {
        std::vector<std::string> used_icons;
        for (const auto& acc : list_accounts(false)) {
            if (acc.icon.has_value() && !acc.icon->empty()) {
                used_icons.push_back(*acc.icon);
            }
        }
        resolved_icon = pick_account_icon(clean_name, used_icons);
    }

    auto stmt = db_.prepare(R"SQL(
        INSERT INTO accounts (
            id, owner_user_id, name, currency, initial_balance_cents,
            color, icon, notes, is_archived, sync_version, created_at, updated_at, deleted_at
        ) VALUES (?1, ?2, ?3, 'EUR', ?4, ?5, ?6, ?7, 0, 1, ?8, ?9, NULL);
    )SQL");
    stmt.bind_text(1, id);
    stmt.bind_text(2, db_.current_user_id());
    stmt.bind_text(3, clean_name);
    stmt.bind_int64(4, initial_cents);
    stmt.bind_text(5, resolved_color);
    stmt.bind_text(6, resolved_icon);
    stmt.bind_optional_text(7, input.notes);
    stmt.bind_text(8, now);
    stmt.bind_text(9, now);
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
        throw DomainError("El nombre de la cuenta es obligatorio (RF-02).");
    }
    if (!existing->is_archived) {
        validate_unique_account_name(clean_name, input.id);
    }

    // RF-02: initial_balance_cents NO se modifica al editar una cuenta
    const std::string now = utc_now_iso8601();
    auto stmt = db_.prepare(R"SQL(
        UPDATE accounts
        SET name = ?1,
            color = ?2,
            icon = ?3,
            notes = ?4,
            sync_version = sync_version + 1,
            updated_at = ?5
        WHERE id = ?6 AND deleted_at IS NULL;
    )SQL");
    stmt.bind_text(1, clean_name);
    stmt.bind_optional_text(2, input.color);
    stmt.bind_optional_text(3, input.icon);
    stmt.bind_optional_text(4, input.notes);
    stmt.bind_text(5, now);
    stmt.bind_text(6, input.id);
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
        SELECT id, owner_user_id, name, currency, initial_balance_cents,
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
        SELECT id, owner_user_id, name, currency, initial_balance_cents,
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

Cents CaronteRepository::get_active_net_worth() {
    // RF-04 y RN-04: suma exclusivamente cuentas activas (nunca cuentas archivadas)
    Cents total = 0;
    for (const auto& acc : list_accounts(false)) {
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
        throw DomainError("El nombre de la categoria es obligatorio (RF-07).");
    }
    validate_unique_category_name(clean_name);

    const std::string id = generate_uuid_v4();
    const std::string now = utc_now_iso8601();

    // RF-07: si el usuario no indica color o icono al crear, asignar aleatoriamente (siempre configurables)
    const std::string resolved_color =
        (input.color.has_value() && !trim(*input.color).empty())
            ? trim(*input.color)
            : random_default_color();
    const std::string resolved_icon =
        (input.icon.has_value() && !trim(*input.icon).empty())
            ? trim(*input.icon)
            : random_category_icon();

    auto stmt = db_.prepare(R"SQL(
        INSERT INTO categories (
            id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at
        ) VALUES (?1, ?2, ?3, ?4, ?5, 0, 1, ?6, ?7, NULL);
    )SQL");
    stmt.bind_text(1, id);
    stmt.bind_text(2, db_.current_user_id());
    stmt.bind_text(3, clean_name);
    stmt.bind_text(4, resolved_color);
    stmt.bind_text(5, resolved_icon);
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
        throw DomainError("El nombre de la categoria es obligatorio (RF-07).");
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

void CaronteRepository::delete_category(const std::string& category_id) {
    auto tx = db_.begin_transaction();

    {
        auto check = db_.prepare("SELECT 1 FROM categories WHERE id = ?1 AND deleted_at IS NULL;");
        check.bind_text(1, category_id);
        if (!check.step()) {
            throw DomainError("Categoria no encontrada: " + category_id);
        }
    }

    const std::string now = utc_now_iso8601();

    // RN-05 / RF-07: todos los movimientos permanecen intactos y pasan a "sin categoria" (category_id = NULL)
    {
        auto clear_stmt = db_.prepare(R"SQL(
            UPDATE transactions
            SET category_id = NULL,
                sync_version = sync_version + 1,
                updated_at = ?1
            WHERE category_id = ?2 AND deleted_at IS NULL;
        )SQL");
        clear_stmt.bind_text(1, now);
        clear_stmt.bind_text(2, category_id);
        clear_stmt.execute();
    }

    // Borrado logico de la categoria (RNF-04)
    {
        auto del_cat = db_.prepare(R"SQL(
            UPDATE categories
            SET deleted_at = ?1,
                sync_version = sync_version + 1,
                updated_at = ?1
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

    // Categoria siempre opcional en todos los tipos de movimiento (RF-09, RF-10, RN-05)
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
    stmt.bind_text(2, db_.current_user_id());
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
    // RF-13: filtros combinables (multiples cuentas, multiples categorias, fechas, tipo, texto y ordenacion)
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
    if (!filter.account_ids.empty()) {
        std::string placeholders;
        for (std::size_t i = 0; i < filter.account_ids.size(); ++i) {
            const int idx = next_idx++;
            if (i > 0) placeholders += ", ";
            placeholders += "?" + std::to_string(idx);
            params.push_back({idx, filter.account_ids[i]});
        }
        sql += " AND (t.account_id IN (" + placeholders + ") OR t.destination_account_id IN (" + placeholders + "))";
    }
    if (filter.only_uncategorized) {
        sql += " AND t.category_id IS NULL";
    } else if (!filter.category_ids.empty()) {
        std::string placeholders;
        for (std::size_t i = 0; i < filter.category_ids.size(); ++i) {
            const int idx = next_idx++;
            if (i > 0) placeholders += ", ";
            placeholders += "?" + std::to_string(idx);
            params.push_back({idx, filter.category_ids[i]});
        }
        sql += " AND t.category_id IN (" + placeholders + ")";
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

    const std::string dir = (filter.sort_direction == SortDirection::Asc) ? "ASC" : "DESC";
    if (filter.sort_by == TransactionSortField::Amount) {
        sql += " ORDER BY t.amount_cents " + dir + ", t.transaction_date DESC, t.created_at DESC;";
    } else {
        sql += " ORDER BY t.transaction_date " + dir + ", t.created_at " + dir + ";";
    }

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
// CONTROL MENSUAL Y MEDIA HISTORICA (RF-15..RF-18, RN-02)
// ============================================================

MonthlyGlobalSummary CaronteRepository::get_monthly_global_summary(const std::string& month) {
    if (!is_valid_iso_month(month)) {
        throw DomainError("El mes debe tener formato YYYY-MM.");
    }

    const std::string start_date = month + "-01";
    const std::string end_date = month + "-31";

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

std::vector<MonthlySpendingComparison> CaronteRepository::get_monthly_spending_comparisons(const std::string& month) {
    if (!is_valid_iso_month(month)) {
        throw DomainError("El mes debe tener formato YYYY-MM.");
    }

    const std::string start_date = month + "-01";
    const std::string end_date = month + "-31";

    std::vector<MonthlySpendingComparison> results;

    // 1. Comparativa GLOBAL del mes (RF-15, RF-16, RF-17)
    Cents global_spent = 0;
    {
        auto stmt = db_.prepare(R"SQL(
            SELECT COALESCE(SUM(amount_cents), 0)
            FROM transactions
            WHERE deleted_at IS NULL
              AND type = 'EXPENSE'
              AND transaction_date >= ?1
              AND transaction_date <= ?2;
        )SQL");
        stmt.bind_text(1, start_date);
        stmt.bind_text(2, end_date);
        stmt.step_required();
        global_spent = stmt.column_int64(0);
    }

    std::int64_t global_hist_months = 0;
    Cents global_hist_total = 0;
    {
        // Media solo sobre meses anteriores con gasto real > 0 (RF-16)
        auto stmt = db_.prepare(R"SQL(
            SELECT COUNT(*), COALESCE(SUM(month_total), 0)
            FROM (
                SELECT substr(transaction_date, 1, 7) AS ym, SUM(amount_cents) AS month_total
                FROM transactions
                WHERE deleted_at IS NULL
                  AND type = 'EXPENSE'
                  AND substr(transaction_date, 1, 7) < ?1
                GROUP BY ym
                HAVING month_total > 0
            );
        )SQL");
        stmt.bind_text(1, month);
        stmt.step_required();
        global_hist_months = stmt.column_int64(0);
        global_hist_total = stmt.column_int64(1);
    }

    results.push_back(build_spending_comparison(
        month, std::nullopt, std::nullopt, global_spent, global_hist_months, global_hist_total
    ));

    // 2. Comparativa por cada CATEGORIA activa (RF-15, RF-16, RF-17)
    for (const auto& cat : list_categories(false)) {
        Cents cat_spent = 0;
        {
            auto stmt = db_.prepare(R"SQL(
                SELECT COALESCE(SUM(amount_cents), 0)
                FROM transactions
                WHERE deleted_at IS NULL
                  AND type = 'EXPENSE'
                  AND category_id = ?1
                  AND transaction_date >= ?2
                  AND transaction_date <= ?3;
            )SQL");
            stmt.bind_text(1, cat.id);
            stmt.bind_text(2, start_date);
            stmt.bind_text(3, end_date);
            stmt.step_required();
            cat_spent = stmt.column_int64(0);
        }

        std::int64_t cat_hist_months = 0;
        Cents cat_hist_total = 0;
        {
            // Meses anteriores sin gasto en esta categoria NO existen para esta categoria (RF-16)
            auto stmt = db_.prepare(R"SQL(
                SELECT COUNT(*), COALESCE(SUM(month_total), 0)
                FROM (
                    SELECT substr(transaction_date, 1, 7) AS ym, SUM(amount_cents) AS month_total
                    FROM transactions
                    WHERE deleted_at IS NULL
                      AND type = 'EXPENSE'
                      AND category_id = ?1
                      AND substr(transaction_date, 1, 7) < ?2
                    GROUP BY ym
                    HAVING month_total > 0
                );
            )SQL");
            stmt.bind_text(1, cat.id);
            stmt.bind_text(2, month);
            stmt.step_required();
            cat_hist_months = stmt.column_int64(0);
            cat_hist_total = stmt.column_int64(1);
        }

        results.push_back(build_spending_comparison(
            month, cat.id, cat.name, cat_spent, cat_hist_months, cat_hist_total
        ));
    }

    return results;
}

} // namespace caronte
