[Índice Maestro](./README.md) › **Modelo de Datos Conceptual**

# Modelo de Datos Conceptual

El modelo de datos de **Caronte** está diseñado desde la versión 1.0 para garantizar precisión contable ([RN-06](./reglas-negocio/RN-06.md)), integridad transaccional ([RNF-02](./no-funcionales/RNF-02.md)), categorías neutras ([RN-05](./reglas-negocio/RN-05.md)), traspasos atómicos ([RN-02](./reglas-negocio/RN-02.md)) y preparación directa para sincronización offline-first ([RNF-04](./no-funcionales/RNF-04.md)) y cuentas compartidas ([RNF-05](./no-funcionales/RNF-05.md)).

## Diagrama Entidad-Relación

```mermaid
erDiagram
    USER ||--o{ ACCOUNT : "posee (owner_user_id)"
    USER ||--o{ TRANSACTION : "registra (created_by_user_id)"
    ACCOUNT ||--o{ TRANSACTION : "origen (account_id)"
    ACCOUNT ||--o{ TRANSACTION : "destino traspaso (destination_account_id)"
    CATEGORY ||--o{ TRANSACTION : "clasifica (category_id)"
    CATEGORY ||--o{ BUDGET : "tiene limite (category_id)"

    USER {
        string id PK "UUID"
        string name "Usuario local por defecto en V1"
        string email "Nullable en V1"
        datetime created_at
        datetime updated_at
    }

    ACCOUNT {
        string id PK "UUID"
        string owner_user_id FK
        string name
        string type "Nomina, Ahorro, Efectivo, Otra"
        string currency "EUR por defecto"
        int initial_balance_cents "Opcional, 0 por defecto"
        string color
        string icon
        boolean is_archived
        datetime created_at
        datetime updated_at
        datetime deleted_at "Soft delete"
    }

    CATEGORY {
        string id PK "UUID"
        string owner_user_id FK
        string name "Neutra, sin tipo gasto/ingreso"
        string color
        string icon
        boolean is_archived
        datetime created_at
        datetime updated_at
        datetime deleted_at
    }

    TRANSACTION {
        string id PK "UUID"
        string created_by_user_id FK
        string type "EXPENSE | INCOME | TRANSFER"
        int amount_cents "Siempre > 0"
        string currency "EUR"
        string account_id FK "Cuenta principal u origen"
        string destination_account_id FK "Solo en TRANSFER"
        string category_id FK "Nullable en TRANSFER"
        date transaction_date "YYYY-MM-DD"
        string note
        datetime created_at
        datetime updated_at
        datetime deleted_at
    }

    BUDGET {
        string id PK "UUID"
        string owner_user_id FK
        string category_id FK "Nullable si es presupuesto global"
        string month "YYYY-MM"
        int limit_cents
        datetime created_at
        datetime updated_at
        datetime deleted_at
    }
```

## Notas clave de diseño

- **Importes en céntimos enteros (`*_cents`):** evita cualquier error de redondeo en coma flotante ([RN-06](./reglas-negocio/RN-06.md)).
- **Traspasos en un único registro (`TRANSFER`):** garantiza atomicidad; al editar o borrar un traspaso se actualizan ambas cuentas de forma inseparable ([RN-02](./reglas-negocio/RN-02.md), [RF-10](./funcionales/movimientos/RF-10.md)).
- **Categorías sin campo `type`:** permite reutilizar cualquier categoría en ingresos o gastos y usarla libremente para filtrar ([RN-05](./reglas-negocio/RN-05.md)).
- **Metadatos de sincronización:** `id` (UUID), `created_at`, `updated_at` y `deleted_at` en todas las tablas de dominio ([RNF-04](./no-funcionales/RNF-04.md)).

---

[← Visión y Hoja de Ruta](./vision.md) | [↑ Índice Maestro](./README.md) | [Fuera de Alcance →](./fuera-de-alcance.md)
