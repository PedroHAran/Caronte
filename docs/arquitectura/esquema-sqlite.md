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

- **`foreign_keys = ON`:** en SQLite viene desactivado por defecto; activarlo obliga a la base de datos a impedir que exista un movimiento apuntando a una cuenta o categoría inexistente.
- **`journal_mode = WAL` (*Write-Ahead Logging*):** hace que las lecturas y escrituras sean más rápidas y protege el archivo frente a cortes bruscos de luz o cierres inesperados.

---

## 2. Las 5 tablas de Caronte (Migración `v001`)

Todas las tablas cumplen [RNF-04](../requisitos/no-funcionales/RNF-04.md) (UUID, fechas UTC, borrado lógico `deleted_at` y `sync_version` para Fase 2) y [RNF-05](../requisitos/no-funcionales/RNF-05.md) (usuario propietario y moneda `EUR`):

```sql
-- 1. Usuarios (en V1 existe 1 usuario local creado automáticamente, sin login)
CREATE TABLE users (
    id          TEXT PRIMARY KEY,              -- UUID
    name        TEXT NOT NULL,
    email       TEXT,                          -- NULL en V1
    created_at  TEXT NOT NULL,                 -- UTC ISO-8601 (ej. 2026-11-29T20:00:00Z)
    updated_at  TEXT NOT NULL
);

-- 2. Cuentas (Nómina, Ahorro, etc.)
CREATE TABLE accounts (
    id                    TEXT PRIMARY KEY,    -- UUID
    owner_user_id         TEXT NOT NULL REFERENCES users(id),
    name                  TEXT NOT NULL,
    type                  TEXT,                -- Descriptivo opcional
    currency              TEXT NOT NULL DEFAULT 'EUR',
    initial_balance_cents INTEGER NOT NULL DEFAULT 0,  -- RN-01 y RN-06 (en céntimos: 12,50 € = 1250)
    color                 TEXT,
    icon                  TEXT,
    notes                 TEXT,
    is_archived           INTEGER NOT NULL DEFAULT 0 CHECK (is_archived IN (0, 1)), -- RN-04
    sync_version          INTEGER NOT NULL DEFAULT 1,
    created_at            TEXT NOT NULL,
    updated_at            TEXT NOT NULL,
    deleted_at            TEXT                 -- NULL = activo; fecha UTC = borrado lógico
);

-- 3. Categorías (Neutras: NO tienen tipo gasto/ingreso — RN-05)
CREATE TABLE categories (
    id            TEXT PRIMARY KEY,            -- UUID
    owner_user_id TEXT NOT NULL REFERENCES users(id),
    name          TEXT NOT NULL,               -- Iniciales: Vivienda, Comida, Nómina (RF-06)
    color         TEXT,
    icon          TEXT,
    is_archived   INTEGER NOT NULL DEFAULT 0 CHECK (is_archived IN (0, 1)),
    sync_version  INTEGER NOT NULL DEFAULT 1,
    created_at    TEXT NOT NULL,
    updated_at    TEXT NOT NULL,
    deleted_at    TEXT
);

-- 4. Movimientos (Ingresos, Gastos y Traspasos)
CREATE TABLE transactions (
    id                     TEXT PRIMARY KEY,   -- UUID
    created_by_user_id     TEXT NOT NULL REFERENCES users(id),
    type                   TEXT NOT NULL CHECK (type IN ('INCOME', 'EXPENSE', 'TRANSFER')),
    amount_cents           INTEGER NOT NULL CHECK (amount_cents > 0), -- Siempre positivo; el signo lo marca 'type'
    currency               TEXT NOT NULL DEFAULT 'EUR',
    account_id             TEXT NOT NULL REFERENCES accounts(id),     -- Cuenta principal o cuenta ORIGEN
    destination_account_id TEXT REFERENCES accounts(id),              -- Solo se rellena si type = 'TRANSFER'
    category_id            TEXT REFERENCES categories(id),            -- Opcional en TRANSFER
    transaction_date       TEXT NOT NULL,      -- Formato ISO YYYY-MM-DD (ordenable directamente)
    note                   TEXT,
    sync_version           INTEGER NOT NULL DEFAULT 1,
    created_at             TEXT NOT NULL,
    updated_at             TEXT NOT NULL,
    deleted_at             TEXT,

    -- Garantiza a nivel de BD que un traspaso siempre tiene cuenta destino distinta a la origen (RF-10)
    CHECK (
        (type = 'TRANSFER' AND destination_account_id IS NOT NULL AND destination_account_id <> account_id)
        OR
        (type IN ('INCOME', 'EXPENSE') AND destination_account_id IS NULL)
    )
);

-- 5. Presupuestos mensuales (RF-15 a RF-18)
CREATE TABLE budgets (
    id            TEXT PRIMARY KEY,            -- UUID
    owner_user_id TEXT NOT NULL REFERENCES users(id),
    category_id   TEXT REFERENCES categories(id), -- NULL = presupuesto mensual global
    month         TEXT NOT NULL,               -- Formato YYYY-MM (ej. '2026-11')
    limit_cents   INTEGER NOT NULL CHECK (limit_cents > 0),
    sync_version  INTEGER NOT NULL DEFAULT 1,
    created_at    TEXT NOT NULL,
    updated_at    TEXT NOT NULL,
    deleted_at    TEXT
);
```

---

## 3. Índices para rendimiento instantáneo ([RNF-07](../requisitos/no-funcionales/RNF-07.md))

Los índices funcionan como el índice al final de un libro: evitan que SQLite tenga que leer toda la tabla fila a fila al filtrar o pintar gráficos.

```sql
CREATE INDEX idx_tx_date        ON transactions(transaction_date) WHERE deleted_at IS NULL;
CREATE INDEX idx_tx_account     ON transactions(account_id)       WHERE deleted_at IS NULL;
CREATE INDEX idx_tx_dest        ON transactions(destination_account_id) WHERE deleted_at IS NULL;
CREATE INDEX idx_tx_category    ON transactions(category_id)      WHERE deleted_at IS NULL;
CREATE INDEX idx_tx_type_date   ON transactions(type, transaction_date) WHERE deleted_at IS NULL;
CREATE INDEX idx_budgets_month  ON budgets(month)                 WHERE deleted_at IS NULL;
```

---

## 4. Cómo se traducen nuestras Reglas de Negocio a SQL

### Ejemplo A — Calcular el saldo actual de una cuenta ([RN-01](../requisitos/reglas-negocio/RN-01.md) y [RN-02](../requisitos/reglas-negocio/RN-02.md))

```sql
SELECT
    a.id,
    a.name,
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
WHERE a.deleted_at IS NULL
  AND a.id = :account_id
GROUP BY a.id;
```

**Por qué funciona tan bien:**
- Si es un **Ingreso** en la cuenta -> **suma**.
- Si es un **Gasto** en la cuenta -> **resta**.
- Si es un **Traspaso** donde esta cuenta es **destino** -> **suma**.
- Si es un **Traspaso** donde esta cuenta es **origen** -> **resta**.
- `COALESCE(..., 0)` garantiza que si la cuenta no tiene ningún movimiento todavía, el resultado sea exactamente `initial_balance_cents` (por defecto `0`).

### Ejemplo B — Gastos e ingresos GLOBALES de un mes ([RN-02](../requisitos/reglas-negocio/RN-02.md))

```sql
SELECT
    COALESCE(SUM(CASE WHEN type = 'INCOME'  THEN amount_cents ELSE 0 END), 0) AS total_income_cents,
    COALESCE(SUM(CASE WHEN type = 'EXPENSE' THEN amount_cents ELSE 0 END), 0) AS total_expense_cents
FROM transactions
WHERE deleted_at IS NULL
  AND transaction_date >= :month_start   -- ej. '2026-11-01'
  AND transaction_date <= :month_end;    -- ej. '2026-11-30'
```

Fíjate qué limpio: los registros con `type = 'TRANSFER'` quedan automáticamente fuera de ingresos y gastos globales sin ninguna lógica enrevesada.

---

[← Capas y Estructura](./capas-y-estructura.md) | [↑ Arquitectura](./README.md) | [Dependencias e Instalación →](./dependencias.md)
