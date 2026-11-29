#include "caronte/data/database.hpp"
#include "caronte/core/time_utils.hpp"
#include "caronte/core/uuid.hpp"

#include <array>
#include <utility>

namespace caronte {

// --- Statement ---

Statement::Statement(sqlite3* db, std::string_view sql) : db_(db) {
    const int rc = sqlite3_prepare_v2(
        db_,
        sql.data(),
        static_cast<int>(sql.size()),
        &stmt_,
        nullptr
    );
    if (rc != SQLITE_OK) {
        throw DatabaseError(std::string("Error preparando sentencia SQL: ") + sqlite3_errmsg(db_));
    }
}

Statement::~Statement() {
    if (stmt_ != nullptr) {
        sqlite3_finalize(stmt_);
    }
}

Statement::Statement(Statement&& other) noexcept
    : db_(other.db_), stmt_(other.stmt_) {
    other.db_ = nullptr;
    other.stmt_ = nullptr;
}

Statement& Statement::operator=(Statement&& other) noexcept {
    if (this != &other) {
        if (stmt_ != nullptr) {
            sqlite3_finalize(stmt_);
        }
        db_ = other.db_;
        stmt_ = other.stmt_;
        other.db_ = nullptr;
        other.stmt_ = nullptr;
    }
    return *this;
}

void Statement::bind_text(int index, std::string_view value) {
    const int rc = sqlite3_bind_text(
        stmt_,
        index,
        value.data(),
        static_cast<int>(value.size()),
        SQLITE_TRANSIENT
    );
    if (rc != SQLITE_OK) {
        throw DatabaseError(std::string("Error en bind_text: ") + sqlite3_errmsg(db_));
    }
}

void Statement::bind_optional_text(int index, const std::optional<std::string>& value) {
    if (value.has_value()) {
        bind_text(index, *value);
    } else {
        bind_null(index);
    }
}

void Statement::bind_int64(int index, std::int64_t value) {
    const int rc = sqlite3_bind_int64(stmt_, index, value);
    if (rc != SQLITE_OK) {
        throw DatabaseError(std::string("Error en bind_int64: ") + sqlite3_errmsg(db_));
    }
}

void Statement::bind_null(int index) {
    const int rc = sqlite3_bind_null(stmt_, index);
    if (rc != SQLITE_OK) {
        throw DatabaseError(std::string("Error en bind_null: ") + sqlite3_errmsg(db_));
    }
}

bool Statement::step() {
    const int rc = sqlite3_step(stmt_);
    if (rc == SQLITE_ROW) {
        return true;
    }
    if (rc == SQLITE_DONE) {
        return false;
    }
    throw DatabaseError(std::string("Error ejecutando sentencia SQL: ") + sqlite3_errmsg(db_));
}

void Statement::step_required() {
    if (!step()) {
        throw DatabaseError("Se esperaba una fila en la consulta SQL, pero no se devolvio ninguna.");
    }
}

void Statement::execute() {
    while (step()) {
        // Consumir filas si las hubiera
    }
}

std::string Statement::column_text(int col) const {
    const unsigned char* text = sqlite3_column_text(stmt_, col);
    const int bytes = sqlite3_column_bytes(stmt_, col);
    if (text == nullptr) {
        return {};
    }
    return std::string(reinterpret_cast<const char*>(text), static_cast<std::size_t>(bytes));
}

std::optional<std::string> Statement::column_optional_text(int col) const {
    if (column_is_null(col)) {
        return std::nullopt;
    }
    return column_text(col);
}

std::int64_t Statement::column_int64(int col) const {
    return sqlite3_column_int64(stmt_, col);
}

bool Statement::column_is_null(int col) const {
    return sqlite3_column_type(stmt_, col) == SQLITE_NULL;
}

// --- TransactionGuard ---

TransactionGuard::TransactionGuard(Database& db) : db_(db) {
    db_.exec("BEGIN IMMEDIATE;");
}

TransactionGuard::~TransactionGuard() {
    if (!committed_) {
        try {
            db_.exec("ROLLBACK;");
        } catch (...) {
            // Nunca lanzar excepciones desde un destructor
        }
    }
}

void TransactionGuard::commit() {
    if (!committed_) {
        db_.exec("COMMIT;");
        committed_ = true;
    }
}

// --- Database ---

Database::Database(const std::string& path) {
    const int rc = sqlite3_open_v2(
        path.c_str(),
        &db_,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
        nullptr
    );
    if (rc != SQLITE_OK) {
        std::string msg = db_ ? sqlite3_errmsg(db_) : "No se pudo reservar memoria para SQLite";
        if (db_ != nullptr) {
            sqlite3_close(db_);
            db_ = nullptr;
        }
        throw DatabaseError("Error abriendo base de datos SQLite: " + msg);
    }

    // Integridad referencial y modo WAL obligatorios (RNF-02)
    exec("PRAGMA foreign_keys = ON;");
    exec("PRAGMA journal_mode = WAL;");
}

Database::~Database() {
    if (db_ != nullptr) {
        sqlite3_close(db_);
    }
}

Database::Database(Database&& other) noexcept
    : db_(other.db_), default_user_id_(std::move(other.default_user_id_)) {
    other.db_ = nullptr;
}

Database& Database::operator=(Database&& other) noexcept {
    if (this != &other) {
        if (db_ != nullptr) {
            sqlite3_close(db_);
        }
        db_ = other.db_;
        default_user_id_ = std::move(other.default_user_id_);
        other.db_ = nullptr;
    }
    return *this;
}

void Database::exec(std::string_view sql) {
    char* err_msg = nullptr;
    const int rc = sqlite3_exec(db_, std::string(sql).c_str(), nullptr, nullptr, &err_msg);
    if (rc != SQLITE_OK) {
        std::string msg = err_msg ? err_msg : sqlite3_errmsg(db_);
        if (err_msg != nullptr) {
            sqlite3_free(err_msg);
        }
        throw DatabaseError("Error en SQLite exec: " + msg);
    }
}

Statement Database::prepare(std::string_view sql) {
    return Statement(db_, sql);
}

TransactionGuard Database::begin_transaction() {
    return TransactionGuard(*this);
}

void Database::initialize_schema() {
    auto tx = begin_transaction();

    exec(R"SQL(
        CREATE TABLE IF NOT EXISTS schema_migrations (
            version     INTEGER PRIMARY KEY,
            applied_at  TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS users (
            id          TEXT PRIMARY KEY,
            name        TEXT NOT NULL,
            email       TEXT,
            created_at  TEXT NOT NULL,
            updated_at  TEXT NOT NULL
        );

        CREATE TABLE IF NOT EXISTS accounts (
            id                    TEXT PRIMARY KEY,
            owner_user_id         TEXT NOT NULL REFERENCES users(id),
            name                  TEXT NOT NULL,
            type                  TEXT,
            currency              TEXT NOT NULL DEFAULT 'EUR',
            initial_balance_cents INTEGER NOT NULL DEFAULT 0,
            color                 TEXT,
            icon                  TEXT,
            notes                 TEXT,
            is_archived           INTEGER NOT NULL DEFAULT 0 CHECK (is_archived IN (0, 1)),
            sync_version          INTEGER NOT NULL DEFAULT 1,
            created_at            TEXT NOT NULL,
            updated_at            TEXT NOT NULL,
            deleted_at            TEXT
        );

        CREATE TABLE IF NOT EXISTS categories (
            id            TEXT PRIMARY KEY,
            owner_user_id TEXT NOT NULL REFERENCES users(id),
            name          TEXT NOT NULL,
            color         TEXT,
            icon          TEXT,
            is_archived   INTEGER NOT NULL DEFAULT 0 CHECK (is_archived IN (0, 1)),
            sync_version  INTEGER NOT NULL DEFAULT 1,
            created_at    TEXT NOT NULL,
            updated_at    TEXT NOT NULL,
            deleted_at    TEXT
        );

        CREATE TABLE IF NOT EXISTS transactions (
            id                     TEXT PRIMARY KEY,
            created_by_user_id     TEXT NOT NULL REFERENCES users(id),
            type                   TEXT NOT NULL CHECK (type IN ('INCOME', 'EXPENSE', 'TRANSFER')),
            amount_cents           INTEGER NOT NULL CHECK (amount_cents > 0),
            currency               TEXT NOT NULL DEFAULT 'EUR',
            account_id             TEXT NOT NULL REFERENCES accounts(id),
            destination_account_id TEXT REFERENCES accounts(id),
            category_id            TEXT REFERENCES categories(id),
            transaction_date       TEXT NOT NULL,
            note                   TEXT,
            sync_version           INTEGER NOT NULL DEFAULT 1,
            created_at             TEXT NOT NULL,
            updated_at             TEXT NOT NULL,
            deleted_at             TEXT,
            CHECK (
                (type = 'TRANSFER' AND destination_account_id IS NOT NULL AND destination_account_id <> account_id)
                OR
                (type IN ('INCOME', 'EXPENSE') AND destination_account_id IS NULL)
            )
        );

        CREATE TABLE IF NOT EXISTS budgets (
            id            TEXT PRIMARY KEY,
            owner_user_id TEXT NOT NULL REFERENCES users(id),
            category_id   TEXT REFERENCES categories(id),
            month         TEXT NOT NULL,
            limit_cents   INTEGER NOT NULL CHECK (limit_cents > 0),
            sync_version  INTEGER NOT NULL DEFAULT 1,
            created_at    TEXT NOT NULL,
            updated_at    TEXT NOT NULL,
            deleted_at    TEXT
        );

        CREATE INDEX IF NOT EXISTS idx_tx_date       ON transactions(transaction_date)       WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_tx_account    ON transactions(account_id)             WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_tx_dest       ON transactions(destination_account_id) WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_tx_category   ON transactions(category_id)            WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_tx_type_date  ON transactions(type, transaction_date) WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_budgets_month ON budgets(month)                       WHERE deleted_at IS NULL;
    )SQL");

    // Comprobar si es una base de datos recien creada (sin migracion v1 aplicada)
    bool migration_v1_exists = false;
    {
        auto stmt = prepare("SELECT 1 FROM schema_migrations WHERE version = 1;");
        migration_v1_exists = stmt.step();
    }

    const std::string now = utc_now_iso8601();

    if (!migration_v1_exists) {
        // Usuario local por defecto en V1 sin login (RNF-03, RNF-05)
        default_user_id_ = generate_uuid_v4();
        {
            auto stmt = prepare(
                "INSERT INTO users (id, name, email, created_at, updated_at) "
                "VALUES (?1, ?2, NULL, ?3, ?4);"
            );
            stmt.bind_text(1, default_user_id_);
            stmt.bind_text(2, "Usuario local");
            stmt.bind_text(3, now);
            stmt.bind_text(4, now);
            stmt.execute();
        }

        // Exactamente las 3 categorias iniciales neutras acordadas (RF-06, RN-05)
        struct SeedCategory {
            const char* name;
            const char* color;
            const char* icon;
        };
        const std::array<SeedCategory, 3> initial_categories{{
            {"Vivienda", "#3B82F6", "home"},
            {"Comida",   "#F59E0B", "utensils"},
            {"Nómina",   "#10B981", "wallet"}
        }};

        for (const auto& cat : initial_categories) {
            auto stmt = prepare(
                "INSERT INTO categories (id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at) "
                "VALUES (?1, ?2, ?3, ?4, ?5, 0, 1, ?6, ?7, NULL);"
            );
            stmt.bind_text(1, generate_uuid_v4());
            stmt.bind_text(2, default_user_id_);
            stmt.bind_text(3, cat.name);
            stmt.bind_text(4, cat.color);
            stmt.bind_text(5, cat.icon);
            stmt.bind_text(6, now);
            stmt.bind_text(7, now);
            stmt.execute();
        }

        {
            auto stmt = prepare("INSERT INTO schema_migrations (version, applied_at) VALUES (1, ?1);");
            stmt.bind_text(1, now);
            stmt.execute();
        }
    } else {
        auto stmt = prepare("SELECT id FROM users ORDER BY created_at ASC LIMIT 1;");
        if (!stmt.step()) {
            throw DatabaseError("Base de datos inconsistente: no existe ningun usuario local.");
        }
        default_user_id_ = stmt.column_text(0);
    }

    tx.commit();
}

} // namespace caronte
