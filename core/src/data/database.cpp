#include "caronte/data/database.hpp"
#include "caronte/core/category_defaults.hpp"
#include "caronte/core/time_utils.hpp"
#include "caronte/core/uuid.hpp"

#include <array>
#include <cctype>
#include <utility>

namespace caronte {

namespace {

std::string trim_name(std::string_view sv) {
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

} // namespace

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
    : db_(other.db_), current_user_id_(std::move(other.current_user_id_)) {
    other.db_ = nullptr;
}

Database& Database::operator=(Database&& other) noexcept {
    if (this != &other) {
        if (db_ != nullptr) {
            sqlite3_close(db_);
        }
        db_ = other.db_;
        current_user_id_ = std::move(other.current_user_id_);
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

    // 4 tablas de dominio (users, accounts sin type, categories, transactions) + schema_migrations (RNF-02, RNF-04, RNF-05)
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

        CREATE INDEX IF NOT EXISTS idx_tx_date      ON transactions(transaction_date)       WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_tx_account   ON transactions(account_id)             WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_tx_dest      ON transactions(destination_account_id) WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_tx_category  ON transactions(category_id)            WHERE deleted_at IS NULL;
        CREATE INDEX IF NOT EXISTS idx_tx_type_date ON transactions(type, transaction_date) WHERE deleted_at IS NULL;
    )SQL");

    bool migration_v1_exists = false;
    {
        auto stmt = prepare("SELECT 1 FROM schema_migrations WHERE version = 1;");
        migration_v1_exists = stmt.step();
    }

    if (!migration_v1_exists) {
        auto stmt = prepare("INSERT INTO schema_migrations (version, applied_at) VALUES (1, ?1);");
        stmt.bind_text(1, utc_now_iso8601());
        stmt.execute();
    }

    // Cargar el usuario existente si ya se completo el primer arranque (RNF-03)
    {
        auto stmt = prepare("SELECT id FROM users ORDER BY created_at ASC LIMIT 1;");
        if (stmt.step()) {
            current_user_id_ = stmt.column_text(0);
        } else {
            current_user_id_.clear();
        }
    }

    tx.commit();
}

User Database::setup_initial_user(const std::string& name) {
    const std::string clean_name = trim_name(name);
    if (clean_name.empty()) {
        throw std::invalid_argument("El nombre de usuario inicial es obligatorio (RNF-03).");
    }
    if (has_initial_user()) {
        throw DatabaseError("Ya existe un usuario inicial registrado en esta base de datos.");
    }

    auto tx = begin_transaction();
    const std::string user_id = generate_uuid_v4();
    const std::string now = utc_now_iso8601();

    {
        auto stmt = prepare(
            "INSERT INTO users (id, name, email, created_at, updated_at) "
            "VALUES (?1, ?2, NULL, ?3, ?4);"
        );
        stmt.bind_text(1, user_id);
        stmt.bind_text(2, clean_name);
        stmt.bind_text(3, now);
        stmt.bind_text(4, now);
        stmt.execute();
    }

    // Exactamente las 3 categorias iniciales neutras con color e icono aleatorios configurables (RF-06, RF-07, RN-05)
    const std::array<const char*, 3> initial_categories{"Vivienda", "Comida", "Nómina"};
    for (const char* cat_name : initial_categories) {
        auto stmt = prepare(
            "INSERT INTO categories (id, owner_user_id, name, color, icon, is_archived, sync_version, created_at, updated_at, deleted_at) "
            "VALUES (?1, ?2, ?3, ?4, ?5, 0, 1, ?6, ?7, NULL);"
        );
        stmt.bind_text(1, generate_uuid_v4());
        stmt.bind_text(2, user_id);
        stmt.bind_text(3, cat_name);
        stmt.bind_text(4, random_category_color());
        stmt.bind_text(5, random_category_icon());
        stmt.bind_text(6, now);
        stmt.bind_text(7, now);
        stmt.execute();
    }

    tx.commit();
    current_user_id_ = user_id;

    return User{
        .id = user_id,
        .name = clean_name,
        .email = std::nullopt,
        .created_at = now,
        .updated_at = now
    };
}

std::optional<User> Database::current_user() {
    if (current_user_id_.empty()) {
        return std::nullopt;
    }
    auto stmt = prepare("SELECT id, name, email, created_at, updated_at FROM users WHERE id = ?1;");
    stmt.bind_text(1, current_user_id_);
    if (!stmt.step()) {
        return std::nullopt;
    }
    return User{
        .id = stmt.column_text(0),
        .name = stmt.column_text(1),
        .email = stmt.column_optional_text(2),
        .created_at = stmt.column_text(3),
        .updated_at = stmt.column_text(4)
    };
}

const std::string& Database::current_user_id() const {
    if (current_user_id_.empty()) {
        throw DatabaseError("Debe registrarse el nombre de usuario inicial antes de operar (RNF-03).");
    }
    return current_user_id_;
}

} // namespace caronte
