#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "caronte/core/time_utils.hpp"
#include "caronte/core/types.hpp"
#include "caronte/core/uuid.hpp"
#include "caronte/data/caronte_repository.hpp"
#include "caronte/data/database.hpp"

#include <algorithm>
#include <string>
#include <vector>

using namespace caronte;

namespace {

Database create_memory_db() {
    Database db(":memory:");
    db.initialize_schema();
    return db;
}

std::string find_category_id(CaronteRepository& repo, const std::string& name) {
    for (const auto& cat : repo.list_categories(true)) {
        if (cat.name == name) return cat.id;
    }
    FAIL("Categoria no encontrada: " << name);
    return {};
}

} // namespace

TEST_CASE("RF-06 y RN-05: BD nueva crea exactamente Vivienda, Comida y Nomina (neutras)", "[categorias][RF-06][RN-05]") {
    auto db = create_memory_db();
    CaronteRepository repo(db);

    const auto categories = repo.list_categories();
    REQUIRE(categories.size() == 3);

    std::vector<std::string> names;
    for (const auto& c : categories) {
        names.push_back(c.name);
        REQUIRE(c.id.size() == 36); // UUID v4 (RNF-04)
        REQUIRE(!c.created_at.empty());
    }
    std::sort(names.begin(), names.end());

    const std::vector<std::string> expected{"Comida", "Nómina", "Vivienda"};
    REQUIRE(names == expected);
}

TEST_CASE("RF-08: No se permiten categorias duplicadas ignorando mayusculas y espacios", "[categorias][RF-08]") {
    auto db = create_memory_db();
    CaronteRepository repo(db);

    REQUIRE_THROWS_AS(repo.create_category({" comida "}), DomainError);
    REQUIRE_THROWS_AS(repo.create_category({"NÓMINA"}), DomainError);

    const auto ocio = repo.create_category({"Ocio", "#8B5CF6", "gamepad"});
    REQUIRE(ocio.name == "Ocio");
    REQUIRE(repo.list_categories().size() == 4);
}

TEST_CASE("RN-01 y RF-01: Cuentas con o sin saldo inicial y calculo exacto de saldo", "[cuentas][RN-01][RF-01]") {
    auto db = create_memory_db();
    CaronteRepository repo(db);

    // Cuenta sin saldo inicial -> parte de 0,00 EUR
    const auto sin_saldo = repo.create_account({.name = "Efectivo"});
    REQUIRE(sin_saldo.initial_balance_cents == 0);
    REQUIRE(repo.get_account_balance(sin_saldo.id) == 0);

    // Cuenta con saldo inicial -> parte de 1.500,00 EUR
    const auto nomina = repo.create_account({
        .name = "Nómina",
        .type = "Nómina",
        .initial_balance_cents = 150000
    });
    REQUIRE(nomina.initial_balance_cents == 150000);
    REQUIRE(repo.get_account_balance(nomina.id) == 150000);

    // Categoria neutra Comida usada en un gasto Y en un ingreso (reembolso) (RN-05)
    const auto comida_id = find_category_id(repo, "Comida");

    repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 4550, // -45,50 EUR
        .account_id = nomina.id,
        .category_id = comida_id,
        .transaction_date = "2026-11-10",
        .note = "Compra supermercado"
    });
    repo.create_transaction({
        .type = TransactionType::Income,
        .amount_cents = 1550, // +15,50 EUR (reembolso de cena compartida en la misma categoria Comida)
        .account_id = nomina.id,
        .category_id = comida_id,
        .transaction_date = "2026-11-11",
        .note = "Bizum amigo cena"
    });

    // 1500,00 - 45,50 + 15,50 = 1470,00 EUR
    REQUIRE(repo.get_account_balance(nomina.id) == 147000);
    REQUIRE(format_eur(repo.get_account_balance(nomina.id)) == "1.470,00 €");
}

TEST_CASE("RN-02 y RF-10: Traspasos cuentan por cuenta pero NO en el computo global", "[traspasos][RN-02][RF-10]") {
    auto db = create_memory_db();
    CaronteRepository repo(db);

    const auto nomina = repo.create_account({.name = "Nómina", .initial_balance_cents = 100000}); // 1.000,00 €
    const auto ahorro = repo.create_account({.name = "Ahorro", .initial_balance_cents = 50000});  //   500,00 €

    REQUIRE(repo.get_total_net_worth() == 150000);

    // Traspaso de 100,00 EUR de Nomina a Ahorro
    const auto transfer = repo.create_transaction({
        .type = TransactionType::Transfer,
        .amount_cents = 10000,
        .account_id = nomina.id,
        .destination_account_id = ahorro.id,
        .transaction_date = "2026-11-15",
        .note = "Ahorro mensual"
    });
    REQUIRE(transfer.type == TransactionType::Transfer);

    // Vista por cuenta: SI cuenta como salida en Nomina y entrada en Ahorro
    const auto nomina_summary = repo.get_account_summary(nomina.id, "2026-11-01", "2026-11-30");
    REQUIRE(nomina_summary.current_balance_cents == 90000);  // 900,00 €
    REQUIRE(nomina_summary.total_outflows_cents == 10000);   // 100,00 € salida
    REQUIRE(nomina_summary.total_inflows_cents == 0);

    const auto ahorro_summary = repo.get_account_summary(ahorro.id, "2026-11-01", "2026-11-30");
    REQUIRE(ahorro_summary.current_balance_cents == 60000);  // 600,00 €
    REQUIRE(ahorro_summary.total_inflows_cents == 10000);    // 100,00 € entrada
    REQUIRE(ahorro_summary.total_outflows_cents == 0);

    // Vista global: NO suma a ingresos ni gastos globales y el patrimonio es identico
    const auto global = repo.get_monthly_global_summary("2026-11");
    REQUIRE(global.total_income_cents == 0);
    REQUIRE(global.total_expense_cents == 0);
    REQUIRE(global.net_balance_cents == 0);
    REQUIRE(repo.get_total_net_worth() == 150000);

    // No se permite traspaso a la misma cuenta
    REQUIRE_THROWS_AS(repo.create_transaction({
        .type = TransactionType::Transfer,
        .amount_cents = 5000,
        .account_id = nomina.id,
        .destination_account_id = nomina.id,
        .transaction_date = "2026-11-16"
    }), DomainError);
}

TEST_CASE("RN-03: Editar y eliminar logicamente movimientos actualiza saldos y conserva deleted_at", "[movimientos][RN-03]") {
    auto db = create_memory_db();
    CaronteRepository repo(db);

    const auto nomina = repo.create_account({.name = "Nómina", .initial_balance_cents = 10000});
    const auto comida_id = find_category_id(repo, "Comida");

    const auto tx = repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 2500,
        .account_id = nomina.id,
        .category_id = comida_id,
        .transaction_date = "2026-11-20",
        .note = "Cena"
    });
    REQUIRE(repo.get_account_balance(nomina.id) == 7500);

    // Editar: cambiar de Gasto a Ingreso y modificar importe (RF-11)
    const auto updated = repo.update_transaction({
        .id = tx.id,
        .type = TransactionType::Income,
        .amount_cents = 3000,
        .account_id = nomina.id,
        .category_id = comida_id,
        .transaction_date = "2026-11-20",
        .note = "Devolucion cena"
    });
    REQUIRE(updated.sync_version == 2);
    REQUIRE(repo.get_account_balance(nomina.id) == 13000);

    // Eliminar (borrado logico)
    repo.delete_transaction(tx.id);
    REQUIRE(!repo.find_transaction_by_id(tx.id).has_value());
    REQUIRE(repo.get_account_balance(nomina.id) == 10000);

    // Verificar que el registro sigue en SQLite con deleted_at relleno (RNF-04)
    auto raw_check = db.prepare("SELECT deleted_at FROM transactions WHERE id = ?1;");
    raw_check.bind_text(1, tx.id);
    REQUIRE(raw_check.step());
    REQUIRE(!raw_check.column_is_null(0));
}

TEST_CASE("RN-04: Archivar cuenta bloquea nuevos movimientos pero conserva historial", "[cuentas][RN-04]") {
    auto db = create_memory_db();
    CaronteRepository repo(db);

    const auto antigua = repo.create_account({.name = "Cuenta Antigua", .initial_balance_cents = 20000});
    repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 5000,
        .account_id = antigua.id,
        .transaction_date = "2026-10-05",
        .note = "Ultimo recibo"
    });

    repo.set_account_archived(antigua.id, true);

    // Oculta en listado activo, visible si se incluyen archivadas
    REQUIRE(repo.list_accounts(false).empty());
    REQUIRE(repo.list_accounts(true).size() == 1);

    // Bloquea nuevos movimientos mientras esta archivada
    REQUIRE_THROWS_AS(repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 1000,
        .account_id = antigua.id,
        .transaction_date = "2026-11-01"
    }), DomainError);

    // Su historial sigue intacto
    const auto history = repo.list_transactions({.account_id = antigua.id, .include_archived_accounts = true});
    REQUIRE(history.size() == 1);
    REQUIRE(repo.get_account_balance(antigua.id) == 15000);

    // Desarchivar reactiva la cuenta
    repo.set_account_archived(antigua.id, false);
    REQUIRE(repo.list_accounts(false).size() == 1);
}

TEST_CASE("RN-05: Eliminar categoria con movimientos exige reasignacion y nunca borra movimientos", "[categorias][RN-05]") {
    auto db = create_memory_db();
    CaronteRepository repo(db);

    const auto cuenta = repo.create_account({.name = "Nómina"});
    const auto comida_id = find_category_id(repo, "Comida");
    const auto vivienda_id = find_category_id(repo, "Vivienda");

    const auto tx = repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 1200,
        .account_id = cuenta.id,
        .category_id = comida_id,
        .transaction_date = "2026-11-22"
    });

    // Sin reasignar -> debe fallar
    REQUIRE_THROWS_AS(repo.delete_category(comida_id), DomainError);

    // Reasignando a Vivienda -> exito y el movimiento pasa a Vivienda
    repo.delete_category(comida_id, vivienda_id);
    const auto reloaded = repo.find_transaction_by_id(tx.id);
    REQUIRE(reloaded.has_value());
    REQUIRE(reloaded->category_id == vivienda_id);
}

TEST_CASE("RF-15..RF-17: Presupuestos mensuales calculan gasto, alerta >=80% y exceso >100%", "[presupuestos][RF-15][RF-17]") {
    auto db = create_memory_db();
    CaronteRepository repo(db);

    const auto nomina = repo.create_account({.name = "Nómina", .initial_balance_cents = 300000});
    const auto ahorro = repo.create_account({.name = "Ahorro"});
    const auto comida_id = find_category_id(repo, "Comida");
    const auto vivienda_id = find_category_id(repo, "Vivienda");

    // Presupuesto global: 1.000,00 EUR; Comida: 200,00 EUR; Vivienda: 700,00 EUR
    repo.upsert_budget({.category_id = std::nullopt, .month = "2026-11", .limit_cents = 100000});
    repo.upsert_budget({.category_id = comida_id,    .month = "2026-11", .limit_cents = 20000});
    repo.upsert_budget({.category_id = vivienda_id,  .month = "2026-11", .limit_cents = 70000});

    // Gastos del mes
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 21000, .account_id = nomina.id, .category_id = comida_id,   .transaction_date = "2026-11-05"}); // 105 % -> Exceeded
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 60000, .account_id = nomina.id, .category_id = vivienda_id, .transaction_date = "2026-11-01"}); // 85,7 % -> Warning

    // Un ingreso en Comida y un traspaso NO deben sumar al gasto presupuestado
    repo.create_transaction({.type = TransactionType::Income,   .amount_cents = 5000,  .account_id = nomina.id, .category_id = comida_id, .transaction_date = "2026-11-06"});
    repo.create_transaction({.type = TransactionType::Transfer, .amount_cents = 50000, .account_id = nomina.id, .destination_account_id = ahorro.id, .transaction_date = "2026-11-10"});

    const auto progress = repo.get_monthly_budget_progress("2026-11");
    REQUIRE(progress.size() == 3);

    // 0: Global (810,00 / 1.000,00 -> 81 % -> Warning)
    REQUIRE(!progress[0].budget.category_id.has_value());
    REQUIRE(progress[0].spent_cents == 81000);
    REQUIRE(progress[0].remaining_cents == 19000);
    REQUIRE(progress[0].status == BudgetStatus::Warning);

    // 1: Comida (210,00 / 200,00 -> 105 % -> Exceeded)
    REQUIRE(progress[1].category_name == "Comida");
    REQUIRE(progress[1].spent_cents == 21000);
    REQUIRE(progress[1].remaining_cents == -1000);
    REQUIRE(progress[1].status == BudgetStatus::Exceeded);

    // 2: Vivienda (600,00 / 700,00 -> 85,7 % -> Warning)
    REQUIRE(progress[2].category_name == "Vivienda");
    REQUIRE(progress[2].spent_cents == 60000);
    REQUIRE(progress[2].remaining_cents == 10000);
    REQUIRE(progress[2].status == BudgetStatus::Warning);
}

TEST_CASE("RN-06 y utilidades: Precision monetaria, formato EUR y validacion de fechas", "[core][RN-06]") {
    REQUIRE(Cents{10} + Cents{20} == Cents{30});
    REQUIRE(format_eur(0) == "0,00 €");
    REQUIRE(format_eur(5) == "0,05 €");
    REQUIRE(format_eur(123456) == "1.234,56 €");
    REQUIRE(format_eur(-9876543) == "-98.765,43 €");

    REQUIRE(is_valid_iso_date("2026-11-29"));
    REQUIRE(!is_valid_iso_date("2026-02-30"));
    REQUIRE(is_valid_iso_month("2026-11"));
    REQUIRE(!is_valid_iso_month("2026-13"));
    REQUIRE(generate_uuid_v4().size() == 36);
}
