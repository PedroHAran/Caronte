[Arquitectura](./README.md) › **Esquema SQLite 3 (Explicado)**

# Esquema SQLite 3 — Explicación paso a paso

**SQLite 3** es una base de datos SQL completa que vive en **un único archivo local** (`caronte.db`), sin servidor ni procesos en segundo plano ([RNF-01](../requisitos/no-funcionales/RNF-01.md), [RNF-02](../requisitos/no-funcionales/RNF-02.md)).

---

## 1. Configuración inicial obligatoria al abrir la base de datos

Cada vez que Caronte abre `caronte.db`, ejecuta estos dos comandos SQL (`PRAGMA`):

```sql
PRAGMA foreign_keys = ON;
PRAGMA journal_mode = WAL;
```

- **`foreign_keys = ON`:** obliga a SQLite a impedir referencias a cuentas o categorías inexistentes.
- **`journal_mode = WAL` (*Write-Ahead Logging*):** mejora el rendimiento y protege el archivo frente a cierres inesperados.

---

## 2. Las 4 tablas de dominio de Caronte (+ tabla técnica `schema_migrations`)

Todas las tablas de dominio cumplen [RNF-04](../requisitos/no-funcionales/RNF-04.md) (UUID, fechas UTC, borrado lógico `deleted_at` y `sync_version` para Fase 2) y [RNF-05](../requisitos/no-funcionales/RNF-05.md) (usuario propietario y moneda `EUR`):

```sql
-- Tabla tecnica interna para controlar versiones de migracion del esquema
CREATE TABLE schema_migrations (
    version     INTEGER PRIMARY KEY,
    applied_at  TEXT NOT NULL
);

-- 1. Usuarios (en V1 se crea en el primer arranque con el nombre indicado por el usuario — RNF-03)
CREATE TABLE users (
    id          TEXT PRIMARY KEY,              -- UUID
    name        TEXT NOT NULL,
    email       TEXT,                          -- NULL en V1
    created_at  TEXT NOT NULL,                 -- UTC ISO-8601
    updated_at  TEXT NOT NULL
);

-- 2. Cuentas (sin campo type — RF-01)
CREATE TABLE accounts (
    id                    TEXT PRIMARY KEY,    -- UUID
    owner_user_id         TEXT NOT NULL REFERENCES users(id),
    name                  TEXT NOT NULL,       -- Obligatorio, no vacio, unico entre activas
    currency              TEXT NOT NULL DEFAULT 'EUR',
    initial_balance_cents INTEGER NOT NULL DEFAULT 0,  -- RN-01 y RN-06 (en centimos)
    color                 TEXT,                -- Aleatorio al crear si no se indica, configurable (RF-01)
    icon                  TEXT,                -- Aleatorio al crear si no se indica, configurable (RF-01)
    notes                 TEXT,                -- Opcional configurable
    is_archived           INTEGER NOT NULL DEFAULT 0 CHECK (is_archived IN (0, 1)), -- RN-04
    sync_version          INTEGER NOT NULL DEFAULT 1,
    created_at            TEXT NOT NULL,
    updated_at            TEXT NOT NULL,
    deleted_at            TEXT                 -- NULL = activo; fecha UTC = borrado logico
);

-- 3. Categorias (Etiquetas neutras opcionales — RN-05, RF-06)
CREATE TABLE categories (
    id            TEXT PRIMARY KEY,            -- UUID
    owner_user_id TEXT NOT NULL REFERENCES users(id),
    name          TEXT NOT NULL,               -- Iniciales: Vivienda, Comida, Nomina
    color         TEXT,                        -- Aleatorio al crear si no se indica, configurable (RF-07)
    icon          TEXT,                        -- Aleatorio al crear si no se indica, configurable (RF-07)
    is_archived   INTEGER NOT NULL DEFAULT 0 CHECK (is_archived IN (0, 1)),
    sync_version  INTEGER NOT NULL DEFAULT 1,
    created_at    TEXT NOT NULL,
    updated_at    TEXT NOT NULL,
    deleted_at    TEXT
);

-- 4. Movimientos (Ingresos, Gastos y Traspasos — RF-09, RF-10)
CREATE TABLE transactions (
    id                     TEXT PRIMARY KEY,   -- UUID
    created_by_user_id     TEXT NOT NULL REFERENCES users(id),
    type                   TEXT NOT NULL CHECK (type IN ('INCOME', 'EXPENSE', 'TRANSFER')),
    amount_cents           INTEGER NOT NULL CHECK (amount_cents > 0), -- Siempre positivo
    currency               TEXT NOT NULL DEFAULT 'EUR',
    account_id             TEXT NOT NULL REFERENCES accounts(id),     -- Cuenta principal u ORIGEN
    destination_account_id TEXT REFERENCES accounts(id),              -- Solo si type = 'TRANSFER'
    category_id            TEXT REFERENCES categories(id),            -- Opcional en todos los movimientos
    transaction_date       TEXT NOT NULL,      -- Formato ISO YYYY-MM-DD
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
```

---

## 3. Índices para rendimiento instantáneo ([RNF-07](../requisitos/no-funcionales/RNF-07.md))

```sql
CREATE INDEX idx_tx_date      ON transactions(transaction_date)       WHERE deleted_at IS NULL;
CREATE INDEX idx_tx_account   ON transactions(account_id)             WHERE deleted_at IS NULL;
CREATE INDEX idx_tx_dest      ON transactions(destination_account_id) WHERE deleted_at IS NULL;
CREATE INDEX idx_tx_category  ON transactions(category_id)            WHERE deleted_at IS NULL;
CREATE INDEX idx_tx_type_date ON transactions(type, transaction_date) WHERE deleted_at IS NULL;
```

---

## 4. Consultas SQL clave explicadas

### A — Saldo actual de una cuenta ([RN-01](../requisitos/reglas-negocio/RN-01.md) y [RN-02](../requisitos/reglas-negocio/RN-02.md))

```sql
SELECT
    a.initial_balance_cents + COALESCE(SUM(
        CASE
            WHEN t.type = 'INCOME'   AND t.account_id = a.id             THEN  t.amount_cents
            WHEN t.type = 'EXPENSE'  AND t.account_id = a.id             THEN -t.amount_cents
            WHEN t.type = 'TRANSFER' AND t.destination_account_id = a.id THEN  t.amount_cents
            WHEN t.type = 'TRANSFER' AND t.account_id = a.id             THEN -t.amount_cents
            ELSE 0
        END
    ), 0) AS balance_cents
FROM accounts a
LEFT JOIN transactions t
    ON t.deleted_at IS NULL
   AND (t.account_id = a.id OR t.destination_account_id = a.id)
WHERE a.deleted_at IS NULL AND a.id = ?1
GROUP BY a.id;
```

### B — Media de meses anteriores con gasto para una categoría ([RF-16](../requisitos/funcionales/control-mensual/RF-16.md))

```sql
SELECT COUNT(*) AS months_count, COALESCE(SUM(month_total), 0) AS total_spent
FROM (
    SELECT substr(transaction_date, 1, 7) AS ym, SUM(amount_cents) AS month_total
    FROM transactions
    WHERE deleted_at IS NULL
      AND type = 'EXPENSE'
      AND category_id = ?1
      AND substr(transaction_date, 1, 7) < ?2   -- Estrictamente meses anteriores al consultado
    GROUP BY ym
    HAVING month_total > 0                      -- Meses sin gasto no cuentan como 0 €
);
```

**Por qué funciona tan bien:** la subconsulta agrupa por mes (`YYYY-MM`) y solo incluye meses anteriores donde hubo gasto real (`HAVING month_total > 0`). Así, si en un mes no hubo gasto en *Comida*, ese mes no aparece en la subconsulta y no baja la media artificialmente.

---

[← Capas y Estructura](./capas-y-estructura.md) | [↑ Arquitectura](./README.md) | [Dependencias e Instalación →](./dependencias.md)
