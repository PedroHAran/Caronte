#pragma once

#include "caronte/domain/entities.hpp"

#include <sqlite3.h>

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace caronte {

class DatabaseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Wrapper RAII para sentencias preparadas de SQLite (sqlite3_stmt*).
class Statement {
public:
    Statement(sqlite3* db, std::string_view sql);
    ~Statement();

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    Statement(Statement&& other) noexcept;
    Statement& operator=(Statement&& other) noexcept;

    void bind_text(int index, std::string_view value);
    void bind_optional_text(int index, const std::optional<std::string>& value);
    void bind_int64(int index, std::int64_t value);
    void bind_null(int index);

    [[nodiscard]] bool step();
    void step_required();
    void execute();

    [[nodiscard]] std::string column_text(int col) const;
    [[nodiscard]] std::optional<std::string> column_optional_text(int col) const;
    [[nodiscard]] std::int64_t column_int64(int col) const;
    [[nodiscard]] bool column_is_null(int col) const;

private:
    sqlite3* db_ = nullptr;
    sqlite3_stmt* stmt_ = nullptr;
};

class Database;

// Guardia RAII de transacciones ACID (RNF-02).
class TransactionGuard {
public:
    explicit TransactionGuard(Database& db);
    ~TransactionGuard();

    TransactionGuard(const TransactionGuard&) = delete;
    TransactionGuard& operator=(const TransactionGuard&) = delete;

    void commit();

private:
    Database& db_;
    bool committed_ = false;
};

// Wrapper RAII de conexion SQLite 3 (sqlite3*).
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&& other) noexcept;
    Database& operator=(Database&& other) noexcept;

    void exec(std::string_view sql);
    [[nodiscard]] Statement prepare(std::string_view sql);
    [[nodiscard]] TransactionGuard begin_transaction();

    // Crea el esquema v1 (4 tablas de dominio + schema_migrations + indices) y carga el usuario si ya existe.
    void initialize_schema();

    // Indica si ya se registro el nombre de usuario en el primer arranque (RNF-03).
    [[nodiscard]] bool has_initial_user() const noexcept { return !current_user_id_.empty(); }

    // Registra el nombre del usuario en el primer arranque y crea las 3 categorias iniciales
    // (Vivienda, Comida, Nomina) sin color ni icono fijo (RNF-03, RNF-05, RF-06).
    User setup_initial_user(const std::string& name);

    [[nodiscard]] std::optional<User> current_user();
    [[nodiscard]] sqlite3* raw() const noexcept { return db_; }
    [[nodiscard]] const std::string& current_user_id() const;

private:
    sqlite3* db_ = nullptr;
    std::string current_user_id_;
};

} // namespace caronte
