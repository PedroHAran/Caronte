#pragma once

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
// Al salir de ambito llama automaticamente a sqlite3_finalize().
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

    // Devuelve true si hay una fila disponible (SQLITE_ROW), false si termino (SQLITE_DONE).
    [[nodiscard]] bool step();
    // Avanza exactamente una fila y lanza DatabaseError si no hay resultado.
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

// Guardia RAII de transacciones ACID (RNF-02):
// Si no se llama a commit() antes de destruirse (por ejemplo ante una excepcion), ejecuta ROLLBACK automatico.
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
    // Acepta una ruta de archivo (ej. "caronte.db") o ":memory:" para tests unitarios.
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&& other) noexcept;
    Database& operator=(Database&& other) noexcept;

    void exec(std::string_view sql);
    [[nodiscard]] Statement prepare(std::string_view sql);
    [[nodiscard]] TransactionGuard begin_transaction();

    // Crea el esquema v1 (5 tablas + indices), el usuario local por defecto
    // y las 3 categorias iniciales (Vivienda, Comida, Nomina) si la BD es nueva.
    void initialize_schema();

    [[nodiscard]] sqlite3* raw() const noexcept { return db_; }
    [[nodiscard]] const std::string& default_user_id() const noexcept { return default_user_id_; }

private:
    sqlite3* db_ = nullptr;
    std::string default_user_id_;
};

} // namespace caronte
