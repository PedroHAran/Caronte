#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "caronte/core/time_utils.hpp"
#include "caronte/core/types.hpp"
#include "caronte/core/uuid.hpp"
#include "caronte/data/caronte_repository.hpp"
#include "caronte/data/database.hpp"

#include <algorithm>
#include <set>
#include <string>
#include <vector>

using namespace caronte;

namespace {

Database create_initialized_db(const std::string& user_name = "Pedro") {
    Database db(":memory:");
    db.initialize_schema();
    db.setup_initial_user(user_name);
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

TEST_CASE("RNF-03, RNF-05 y RF-06: Primer arranque pide nombre de usuario y crea 3 categorias sin color fijo", "[onboarding][RNF-03][RF-06]") {
    Database db(":memory:");
    db.initialize_schema();

    // Antes del primer arranque no hay usuario
    REQUIRE(!db.has_initial_user());
    REQUIRE(!db.current_user().has_value());

    // No permite nombre vacio
    REQUIRE_THROWS_AS(db.setup_initial_user("   "), std::invalid_argument);

    // Registrar nombre inicial
    const User user = db.setup_initial_user("Pedro");
    REQUIRE(db.has_initial_user());
    REQUIRE(user.name == "Pedro");
    REQUIRE(user.id.size() == 36);
    REQUIRE(db.current_user().has_value());
    REQUIRE(db.current_user()->name == "Pedro");

    // Verificar exactamente las 3 categorias iniciales neutras con color e icono aleatorios (RF-06, RF-07)
    CaronteRepository repo(db);
    const auto categories = repo.list_categories();
    REQUIRE(categories.size() == 3);

    std::vector<std::string> names;
    for (const auto& c : categories) {
        names.push_back(c.name);
        REQUIRE(c.id.size() == 36);
        REQUIRE(c.color.has_value());
        REQUIRE(c.color->size() == 7);
        REQUIRE((*c.color)[0] == '#');
        REQUIRE(c.icon.has_value());
        REQUIRE(!c.icon->empty());
    }
    std::sort(names.begin(), names.end());

    const std::vector<std::string> expected{"Comida", "Nómina", "Vivienda"};
    REQUIRE(names == expected);
}

TEST_CASE("RF-07 y RF-08: Categorias configurables con color/icono aleatorios por defecto y sin duplicados", "[categorias][RF-07][RF-08]") {
    auto db = create_initialized_db();
    CaronteRepository repo(db);

    REQUIRE_THROWS_AS(repo.create_category({.name = " comida "}), DomainError);
    REQUIRE_THROWS_AS(repo.create_category({.name = "NÓMINA"}), DomainError);

    // Crear sin indicar color ni icono -> asigna aleatorios automaticamente (RF-07)
    const auto transporte = repo.create_category({.name = "Transporte"});
    REQUIRE(transporte.name == "Transporte");
    REQUIRE(transporte.color.has_value());
    REQUIRE(transporte.color->size() == 7);
    REQUIRE((*transporte.color)[0] == '#');
    REQUIRE(transporte.icon.has_value());
    REQUIRE(!transporte.icon->empty());

    // Crear indicando color e icono concretos -> respeta los elegidos por el usuario (RF-07)
    const auto ocio = repo.create_category({.name = "Ocio", .color = "#8B5CF6", .icon = "gamepad"});
    REQUIRE(ocio.name == "Ocio");
    REQUIRE(ocio.color == "#8B5CF6");
    REQUIRE(ocio.icon == "gamepad");
    REQUIRE(repo.list_categories().size() == 5);

    // Editar color, icono y nombre de una categoria inicial
    const auto comida_id = find_category_id(repo, "Comida");
    const auto edited = repo.update_category({.id = comida_id, .name = "Alimentación", .color = "#F59E0B", .icon = "utensils"});
    REQUIRE(edited.name == "Alimentación");
    REQUIRE(edited.color == "#F59E0B");
    REQUIRE(edited.icon == "utensils");
}

TEST_CASE("RF-01, RN-01 y RF-09: Cuentas sin type, saldo inicial opcional y categoria opcional en ingresos/gastos", "[cuentas][RN-01][RF-01][RF-09]") {
    auto db = create_initialized_db();
    CaronteRepository repo(db);

    // Nombre vacio rechazado
    REQUIRE_THROWS_AS(repo.create_account({.name = "   "}), DomainError);

    // Cuenta sin saldo inicial ni color/icono -> 0,00 EUR + color e icono aleatorios (RF-01)
    const auto efectivo = repo.create_account({.name = "Efectivo"});
    REQUIRE(efectivo.initial_balance_cents == 0);
    REQUIRE(repo.get_account_balance(efectivo.id) == 0);
    REQUIRE(efectivo.color.has_value());
    REQUIRE(efectivo.color->size() == 7);
    REQUIRE((*efectivo.color)[0] == '#');
    REQUIRE(efectivo.icon.has_value());
    REQUIRE(!efectivo.icon->empty());

    // Cuenta con saldo inicial, color, icono y notas configurables (respeta los elegidos)
    const auto nomina = repo.create_account({
        .name = "Nómina",
        .initial_balance_cents = 150000,
        .color = "#2563EB",
        .icon = "bank",
        .notes = "Cuenta principal"
    });
    REQUIRE(nomina.initial_balance_cents == 150000);
    REQUIRE(nomina.color == "#2563EB");
    REQUIRE(nomina.icon == "bank");
    REQUIRE(nomina.notes == "Cuenta principal");

    const auto comida_id = find_category_id(repo, "Comida");

    // Gasto con categoria Comida
    repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 4550,
        .account_id = nomina.id,
        .category_id = comida_id,
        .transaction_date = "2026-11-10",
        .note = "Compra supermercado"
    });
    // Ingreso con la MISMA categoria neutra Comida (reembolso)
    repo.create_transaction({
        .type = TransactionType::Income,
        .amount_cents = 1550,
        .account_id = nomina.id,
        .category_id = comida_id,
        .transaction_date = "2026-11-11",
        .note = "Bizum amigo cena"
    });
    // Gasto SIN categoria (RF-09: categoria opcional)
    repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 1000,
        .account_id = nomina.id,
        .category_id = std::nullopt,
        .transaction_date = "2026-11-12",
        .note = "Varios"
    });

    // 1500,00 - 45,50 + 15,50 - 10,00 = 1460,00 EUR
    REQUIRE(repo.get_account_balance(nomina.id) == 146000);
    REQUIRE(format_eur(repo.get_account_balance(nomina.id)) == "1.460,00 €");
}

TEST_CASE("RF-01 y RF-02: Icono por coincidencia de nombre, prioridad a iconos no usados y saldo inicial inmutable", "[cuentas][RF-01][RF-02]") {
    auto db = create_initialized_db();
    CaronteRepository repo(db);

    // Coincidencia directa por nombre (insensible a mayusculas y tildes)
    const auto ahorro = repo.create_account({.name = "Ahorro Casa", .initial_balance_cents = 50000});
    const auto tarjeta = repo.create_account({.name = "Tarjeta Crédito"});
    const auto efectivo = repo.create_account({.name = "Efectivo"});
    const auto nomina = repo.create_account({.name = "Nómina"});

    REQUIRE(ahorro.icon == "piggy-bank");
    REQUIRE(tarjeta.icon == "credit-card");
    REQUIRE(efectivo.icon == "wallet");
    REQUIRE(nomina.icon == "briefcase");

    // Crear 4 cuentas mas con nombres genericos -> deben rellenar los 4 iconos restantes sin repetir ninguno
    std::set<std::string> all_icons{*ahorro.icon, *tarjeta.icon, *efectivo.icon, *nomina.icon};
    for (int i = 1; i <= 4; ++i) {
        const auto acc = repo.create_account({.name = "Cuenta " + std::to_string(i)});
        REQUIRE(acc.icon.has_value());
        all_icons.insert(*acc.icon);
    }
    REQUIRE(all_icons.size() == 8); // Los 8 iconos del catalogo usados antes de repetir

    // RF-02: editar permite cambiar nombre, color, icono (incluso repitiendo icono) y notas,
    // manteniendo INMUTABLE el saldo inicial (500,00 EUR)
    const auto edited = repo.update_account({
        .id = ahorro.id,
        .name = "Ahorro Principal",
        .color = "#059669",
        .icon = "wallet", // Repetido con Efectivo: permitido al editar
        .notes = "Fondo de reserva"
    });
    REQUIRE(edited.name == "Ahorro Principal");
    REQUIRE(edited.icon == "wallet");
    REQUIRE(edited.color == "#059669");
    REQUIRE(edited.notes == "Fondo de reserva");
    REQUIRE(edited.initial_balance_cents == 50000);
    REQUIRE(repo.get_account_balance(ahorro.id) == 50000);
}

TEST_CASE("RN-02 y RF-10: Traspasos (con categoria opcional) cuentan por cuenta pero NO en global", "[traspasos][RN-02][RF-10]") {
    auto db = create_initialized_db();
    CaronteRepository repo(db);

    const auto nomina = repo.create_account({.name = "Nómina", .initial_balance_cents = 100000});
    const auto ahorro = repo.create_account({.name = "Ahorro", .initial_balance_cents = 50000});
    const auto nomina_cat = find_category_id(repo, "Nómina");

    REQUIRE(repo.get_active_net_worth() == 150000);

    // Traspaso de 100,00 EUR con categoria opcional (RF-10)
    const auto transfer = repo.create_transaction({
        .type = TransactionType::Transfer,
        .amount_cents = 10000,
        .account_id = nomina.id,
        .destination_account_id = ahorro.id,
        .category_id = nomina_cat,
        .transaction_date = "2026-11-15",
        .note = "Ahorro mensual"
    });
    REQUIRE(transfer.type == TransactionType::Transfer);
    REQUIRE(transfer.category_id == nomina_cat);

    // Vista por cuenta: SI cuenta como salida en Nomina y entrada en Ahorro
    const auto nomina_summary = repo.get_account_summary(nomina.id, "2026-11-01", "2026-11-30");
    REQUIRE(nomina_summary.current_balance_cents == 90000);
    REQUIRE(nomina_summary.total_outflows_cents == 10000);
    REQUIRE(nomina_summary.total_inflows_cents == 0);

    const auto ahorro_summary = repo.get_account_summary(ahorro.id, "2026-11-01", "2026-11-30");
    REQUIRE(ahorro_summary.current_balance_cents == 60000);
    REQUIRE(ahorro_summary.total_inflows_cents == 10000);
    REQUIRE(ahorro_summary.total_outflows_cents == 0);

    // Vista global: NO suma a ingresos ni gastos globales y el patrimonio es identico
    const auto global = repo.get_monthly_global_summary("2026-11");
    REQUIRE(global.total_income_cents == 0);
    REQUIRE(global.total_expense_cents == 0);
    REQUIRE(global.net_balance_cents == 0);
    REQUIRE(repo.get_active_net_worth() == 150000);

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
    auto db = create_initialized_db();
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

    repo.delete_transaction(tx.id);
    REQUIRE(!repo.find_transaction_by_id(tx.id).has_value());
    REQUIRE(repo.get_account_balance(nomina.id) == 10000);

    auto raw_check = db.prepare("SELECT deleted_at FROM transactions WHERE id = ?1;");
    raw_check.bind_text(1, tx.id);
    REQUIRE(raw_check.step());
    REQUIRE(!raw_check.column_is_null(0));
}

TEST_CASE("RN-04 y RF-04: Archivar cuenta la excluye del patrimonio activo pero conserva historial", "[cuentas][RN-04][RF-04]") {
    auto db = create_initialized_db();
    CaronteRepository repo(db);

    const auto activa = repo.create_account({.name = "Nómina", .initial_balance_cents = 100000});
    const auto antigua = repo.create_account({.name = "Cuenta Antigua", .initial_balance_cents = 20000});
    repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 5000,
        .account_id = antigua.id,
        .transaction_date = "2026-10-05",
        .note = "Ultimo recibo"
    });

    REQUIRE(repo.get_active_net_worth() == 115000);

    repo.set_account_archived(antigua.id, true);

    // Patrimonio total suma SOLO cuentas activas (RF-04, RN-04)
    REQUIRE(repo.get_active_net_worth() == 100000);
    REQUIRE(repo.list_accounts(false).size() == 1);
    REQUIRE(repo.list_accounts(true).size() == 2);

    // Bloquea nuevos movimientos en cuenta archivada
    REQUIRE_THROWS_AS(repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 1000,
        .account_id = antigua.id,
        .transaction_date = "2026-11-01"
    }), DomainError);

    // Historial intacto
    const auto history = repo.list_transactions({
        .account_ids = {antigua.id},
        .include_archived_accounts = true
    });
    REQUIRE(history.size() == 1);
    REQUIRE(repo.get_account_balance(antigua.id) == 15000);

    repo.set_account_archived(antigua.id, false);
    REQUIRE(repo.get_active_net_worth() == 115000);
    REQUIRE(activa.id != antigua.id);
}

TEST_CASE("RN-05 y RF-07: Eliminar categoria deja intactos sus movimientos pasando a sin categoria (NULL)", "[categorias][RN-05]") {
    auto db = create_initialized_db();
    CaronteRepository repo(db);

    const auto cuenta = repo.create_account({.name = "Nómina", .initial_balance_cents = 5000});
    const auto comida_id = find_category_id(repo, "Comida");

    const auto tx = repo.create_transaction({
        .type = TransactionType::Expense,
        .amount_cents = 1200,
        .account_id = cuenta.id,
        .category_id = comida_id,
        .transaction_date = "2026-11-22",
        .note = "Bocadillo"
    });

    // Eliminar la categoria NO falla ni borra movimientos; los pasa a "sin categoria"
    repo.delete_category(comida_id);

    const auto reloaded = repo.find_transaction_by_id(tx.id);
    REQUIRE(reloaded.has_value());
    REQUIRE(!reloaded->category_id.has_value());
    REQUIRE(reloaded->amount_cents == 1200);
    REQUIRE(repo.get_account_balance(cuenta.id) == 3800);

    // Se puede filtrar por movimientos sin categoria
    const auto uncategorized = repo.list_transactions({.only_uncategorized = true});
    REQUIRE(uncategorized.size() == 1);
    REQUIRE(uncategorized[0].id == tx.id);
}

TEST_CASE("RF-13: Filtros multiples por cuentas y categorias y ordenacion por fecha e importe", "[movimientos][RF-13]") {
    auto db = create_initialized_db();
    CaronteRepository repo(db);

    const auto c1 = repo.create_account({.name = "Cuenta 1"});
    const auto c2 = repo.create_account({.name = "Cuenta 2"});
    const auto c3 = repo.create_account({.name = "Cuenta 3"});
    const auto comida = find_category_id(repo, "Comida");
    const auto vivienda = find_category_id(repo, "Vivienda");
    const auto nomina_cat = find_category_id(repo, "Nómina");

    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 5000,  .account_id = c1.id, .category_id = comida,     .transaction_date = "2026-11-01", .note = "Super"});
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 70000, .account_id = c2.id, .category_id = vivienda,   .transaction_date = "2026-11-05", .note = "Alquiler"});
    repo.create_transaction({.type = TransactionType::Income,  .amount_cents = 20000, .account_id = c3.id, .category_id = nomina_cat, .transaction_date = "2026-11-03", .note = "Extra"});

    // Filtrar por multiples cuentas (c1 + c2) y multiples categorias (comida + vivienda), ordenado por importe ASC
    const auto filtered = repo.list_transactions({
        .account_ids = {c1.id, c2.id},
        .category_ids = {comida, vivienda},
        .sort_by = TransactionSortField::Amount,
        .sort_direction = SortDirection::Asc
    });
    REQUIRE(filtered.size() == 2);
    REQUIRE(filtered[0].amount_cents == 5000);
    REQUIRE(filtered[1].amount_cents == 70000);

    // Ordenar todos por importe DESC
    const auto by_amount_desc = repo.list_transactions({
        .sort_by = TransactionSortField::Amount,
        .sort_direction = SortDirection::Desc
    });
    REQUIRE(by_amount_desc.size() == 3);
    REQUIRE(by_amount_desc[0].amount_cents == 70000);
    REQUIRE(by_amount_desc[1].amount_cents == 20000);
    REQUIRE(by_amount_desc[2].amount_cents == 5000);
}

TEST_CASE("RF-15..RF-18: Comparativa de gasto mensual vs media de meses anteriores (sin contar meses con 0 EUR)", "[control-mensual][RF-15][RF-16][RF-17]") {
    auto db = create_initialized_db();
    CaronteRepository repo(db);

    const auto nomina = repo.create_account({.name = "Nómina", .initial_balance_cents = 500000});
    const auto ahorro = repo.create_account({.name = "Ahorro"});
    const auto comida = find_category_id(repo, "Comida");
    const auto vivienda = find_category_id(repo, "Vivienda");

    // Septiembre 2026: Comida 200 EUR, Vivienda 600 EUR
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 20000, .account_id = nomina.id, .category_id = comida,   .transaction_date = "2026-09-10"});
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 60000, .account_id = nomina.id, .category_id = vivienda, .transaction_date = "2026-09-01"});

    // Octubre 2026: SIN gasto en Comida (ese mes NO existe para Comida!), Vivienda 600 EUR
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 60000, .account_id = nomina.id, .category_id = vivienda, .transaction_date = "2026-10-01"});

    // Noviembre 2026: Comida 200 EUR, Vivienda 600 EUR
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 20000, .account_id = nomina.id, .category_id = comida,   .transaction_date = "2026-11-12"});
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 60000, .account_id = nomina.id, .category_id = vivienda, .transaction_date = "2026-11-01"});

    // Diciembre 2026: Comida 300 EUR (media previa de 2 meses = 200 EUR -> 150 % -> Exceeded!)
    //                 Vivienda 500 EUR (media previa de 3 meses = 600 EUR -> 83,3 % -> Warning!)
    //                 Nomina (categoria): 0 meses previos -> NoBaseline!
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 30000, .account_id = nomina.id, .category_id = comida,   .transaction_date = "2026-12-05"});
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 50000, .account_id = nomina.id, .category_id = vivienda, .transaction_date = "2026-12-01"});

    // Un ingreso y un traspaso en diciembre NO alteran el gasto mensual
    repo.create_transaction({.type = TransactionType::Income,   .amount_cents = 5000,  .account_id = nomina.id, .category_id = comida, .transaction_date = "2026-12-06"});
    repo.create_transaction({.type = TransactionType::Transfer, .amount_cents = 50000, .account_id = nomina.id, .destination_account_id = ahorro.id, .transaction_date = "2026-12-10"});

    // En septiembre (primer mes sin historico previo): todo debe ser NoBaseline
    const auto sep = repo.get_monthly_spending_comparisons("2026-09");
    REQUIRE(sep[0].status == SpendingStatus::NoBaseline);
    REQUIRE(!sep[0].historical_average_cents.has_value());

    // En diciembre:
    const auto dec = repo.get_monthly_spending_comparisons("2026-12");
    REQUIRE(dec.size() == 4); // Global + Comida + Nomina + Vivienda

    // Global: sep 800, oct 600, nov 800 -> media 733,33 EUR (73333 cents); dic 800 EUR -> Exceeded
    REQUIRE(!dec[0].category_id.has_value());
    REQUIRE(dec[0].spent_cents == 80000);
    REQUIRE(dec[0].historical_months_count == 3);
    REQUIRE(dec[0].historical_average_cents == 73333);
    REQUIRE(dec[0].status == SpendingStatus::Exceeded);

    // Comida: media de 2 meses (sep 200 + nov 200, oct ignorado!) = 200 EUR; dic 300 EUR -> +100 EUR -> Exceeded
    REQUIRE(dec[1].category_name == "Comida");
    REQUIRE(dec[1].spent_cents == 30000);
    REQUIRE(dec[1].historical_months_count == 2);
    REQUIRE(dec[1].historical_average_cents == 20000);
    REQUIRE(dec[1].difference_cents == 10000);
    REQUIRE(dec[1].percentage_of_average == Catch::Approx(150.0));
    REQUIRE(dec[1].status == SpendingStatus::Exceeded);

    // Nomina (sin gastos previos): NoBaseline
    REQUIRE(dec[2].category_name == "Nómina");
    REQUIRE(dec[2].status == SpendingStatus::NoBaseline);
    REQUIRE(dec[2].historical_months_count == 0);

    // Vivienda: media de 3 meses = 600 EUR; dic 500 EUR (83,3 %) -> Warning
    REQUIRE(dec[3].category_name == "Vivienda");
    REQUIRE(dec[3].spent_cents == 50000);
    REQUIRE(dec[3].historical_months_count == 3);
    REQUIRE(dec[3].historical_average_cents == 60000);
    REQUIRE(dec[3].status == SpendingStatus::Warning);

    // Enero 2027 con gasto bajo en Vivienda (300 EUR frente a media ~575 EUR -> 52 % -> Normal)
    repo.create_transaction({.type = TransactionType::Expense, .amount_cents = 30000, .account_id = nomina.id, .category_id = vivienda, .transaction_date = "2027-01-01"});
    const auto jan = repo.get_monthly_spending_comparisons("2027-01");
    REQUIRE(jan[3].category_name == "Vivienda");
    REQUIRE(jan[3].status == SpendingStatus::Normal);
}

TEST_CASE("RN-06 y utilidades: Precision monetaria, formato EUR y validacion de fechas", "[core][RN-06]") {
    REQUIRE(Cents{10} + Cents{20} == Cents{30});
    REQUIRE(format_eur(0) == "0,00 €");
    REQUIRE(format_eur(5) == "0,05 €");
    REQUIRE(format_eur(123456) == "1.234,56 €");
    REQUIRE(format_eur(-9876543) == "-98.765,43 €");
    REQUIRE(format_eur_input(123456) == "1234,56");
    REQUIRE(format_eur_input(-5) == "-0,05");

    REQUIRE(parse_eur_to_cents("0") == Cents{0});
    REQUIRE(parse_eur_to_cents("1500") == Cents{150000});
    REQUIRE(parse_eur_to_cents("1.500,50 €") == Cents{150050});
    REQUIRE(parse_eur_to_cents("-25,5") == Cents{-2550});
    REQUIRE(parse_eur_to_cents("12.50") == Cents{1250});
    REQUIRE(parse_eur_to_cents("1.500") == Cents{150000});
    REQUIRE(!parse_eur_to_cents("").has_value());
    REQUIRE(!parse_eur_to_cents("10,123").has_value());
    REQUIRE(!parse_eur_to_cents("abc").has_value());

    REQUIRE(is_valid_iso_date("2026-11-29"));
    REQUIRE(!is_valid_iso_date("2026-02-30"));
    REQUIRE(is_valid_iso_month("2026-11"));
    REQUIRE(!is_valid_iso_month("2026-13"));
    REQUIRE(generate_uuid_v4().size() == 36);
}
