[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-04**

# RNF-04 — Esquema preparado para sincronización Offline-First (Fase 2)

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-04` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (base) -> Fase 2 |
| **Prioridad** | Alta |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

Para que en el futuro **Caronte** pueda sincronizar cambios locales con la nube y con una aplicación móvil nativa independiente sin colisiones ni reescrituras de base de datos, todas las tablas sincronizables deberán incluir desde V1:
- Clave primaria **UUID** (v4 o v7), nunca enteros autoincrementales.
- Timestamps en UTC ISO-8601: `created_at` y `updated_at`.
- Borrado lógico: `deleted_at` (nullable).
- Metadatos de control de cambios/sincronización (`version` o `sync_status` / registro de cambios).

## Criterios de verificación

- [ ] Ninguna entidad de dominio usa claves primarias autoincrementales.
- [ ] Todas las operaciones de alta, modificación y borrado actualizan correctamente `created_at`, `updated_at` y `deleted_at`.

## Requisitos relacionados

- [P-04 — Preparada para el futuro desde el día 1](../principios/P-04.md)
- [RN-03 — Edición y eliminación segura de movimientos](../reglas-negocio/RN-03.md)
- [RNF-02 — Persistencia local fiable con SQLite y transacciones ACID](./RNF-02.md)
- [RNF-05 — Esquema preparado para multiusuario y cuentas compartidas (Fase 3)](./RNF-05.md)
- [RNF-06 — Arquitectura desacoplada y portable](./RNF-06.md)

---

[← RNF-03: Acceso directo sin login en local](./RNF-03.md) | [↑ Volver a Requisitos No Funcionales](./README.md) | [RNF-05: Esquema preparado para multiusuario y cuentas compartidas (Fase 3) →](./RNF-05.md)
