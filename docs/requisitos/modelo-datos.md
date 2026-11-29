[Índice Maestro](./README.md) › **Modelo de Datos Conceptual**

# Modelo de Datos Conceptual

El modelo de datos de **Caronte** consta de **4 tablas de dominio** diseñadas desde la versión 1.0 para garantizar precisión contable ([RN-06](./reglas-negocio/RN-06.md)), integridad transaccional ([RNF-02](./no-funcionales/RNF-02.md)), categorías como etiquetas neutras opcionales ([RN-05](./reglas-negocio/RN-05.md)), traspasos atómicos ([RN-02](./reglas-negocio/RN-02.md)) y preparación directa para sincronización offline-first ([RNF-04](./no-funcionales/RNF-04.md)) y cuentas compartidas ([RNF-05](./no-funcionales/RNF-05.md)).

## Diagrama Entidad-Relación

```mermaid
erDiagram
    USER ||--o{ ACCOUNT : "posee (owner_user_id)"
    USER ||--o{ CATEGORY : "posee (owner_user_id)"
    USER ||--o{ TRANSACTION : "registra (created_by_user_id)"
    ACCOUNT ||--o{ TRANSACTION : "origen (account_id)"
    ACCOUNT ||--o{ TRANSACTION : "destino traspaso (destination_account_id)"
    CATEGORY ||--o{ TRANSACTION : "etiqueta opcional (category_id)"

    USER {
        string id PK "UUID"
        string name "Nombre introducido en primer arranque (RNF-03)"
        string email "Nullable en V1"
        datetime created_at
        datetime updated_at
    }

    ACCOUNT {
        string id PK "UUID"
        string owner_user_id FK
        string name "Obligatorio, unico entre activas (RF-01)"
        string currency "EUR por defecto"
        int initial_balance_cents "Opcional, 0 por defecto (RN-01)"
        string color "Aleatorio al crear, configurable (RF-01)"
        string icon "Aleatorio al crear, configurable (RF-01)"
        string notes "Opcional configurable"
        boolean is_archived
        int sync_version
        datetime created_at
        datetime updated_at
        datetime deleted_at "Soft delete"
    }

    CATEGORY {
        string id PK "UUID"
        string owner_user_id FK
        string name "Etiqueta neutra sin tipo gasto/ingreso (RN-05)"
        string color "Aleatorio al crear, configurable (RF-07)"
        string icon "Aleatorio al crear, configurable (RF-07)"
        boolean is_archived
        int sync_version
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
        string category_id FK "Opcional en todos los movimientos"
        date transaction_date "YYYY-MM-DD"
        string note "Opcional"
        int sync_version
        datetime created_at
        datetime updated_at
        datetime deleted_at
    }
```

## Notas clave de diseño

- **Sin tabla de presupuestos fijos:** el control mensual ([RF-15](./funcionales/control-mensual/RF-15.md)–[RF-18](./funcionales/control-mensual/RF-18.md)) se calcula dinámicamente comparando el gasto del mes frente a la media de meses anteriores con gasto.
- **Cuentas sin campo `type`:** cada cuenta se identifica por su nombre libre obligatorio y atributos configurables opcionales ([RF-01](./funcionales/cuentas/RF-01.md)).
- **Importes en céntimos enteros (`*_cents`):** evita cualquier error de redondeo en coma flotante ([RN-06](./reglas-negocio/RN-06.md)).
- **Traspasos en un único registro (`TRANSFER`):** garantiza atomicidad; al editar o borrar un traspaso se actualizan ambas cuentas de forma inseparable ([RN-02](./reglas-negocio/RN-02.md), [RF-10](./funcionales/movimientos/RF-10.md)).
- **Categorías como etiquetas neutras opcionales:** al eliminar una categoría, los movimientos asociados se conservan intactos con `category_id = NULL` ([RN-05](./reglas-negocio/RN-05.md)).

---

[← Visión y Hoja de Ruta](./vision.md) | [↑ Índice Maestro](./README.md) | [Fuera de Alcance →](./fuera-de-alcance.md)
