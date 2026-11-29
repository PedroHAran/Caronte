[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-05**

# RNF-05 — Esquema preparado para multiusuario y cuentas compartidas (Fase 3)

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-05` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (base) -> Fase 3 |
| **Prioridad** | Media |
| **Estado** | Aprobado (v1.1) |

---

## Descripción

Aunque V1 es de usuario individual, la base de datos contemplará desde el inicio una entidad `USER` (creada en el primer arranque con el **nombre introducido por el usuario** según [RNF-03](./RNF-03.md)), campos de propiedad/autoría (`owner_user_id`, `created_by_user_id`) y el campo `currency` (`EUR` por defecto), permitiendo incorporar autenticación y cuentas compartidas en Fase 3 sin migraciones destructivas.

## Criterios de verificación

- [ ] La tabla `users` existe desde la primera migración y almacena el nombre introducido en el primer arranque.
- [ ] Cuentas, categorías y movimientos referencian a su propietario/creador (`owner_user_id` / `created_by_user_id`).

## Requisitos relacionados

- [P-04 — Preparada para el futuro desde el día 1](../principios/P-04.md)
- [RNF-03 — Primer arranque con nombre de usuario y acceso directo sin login](./RNF-03.md)
- [RNF-04 — Esquema preparado para sincronización Offline-First (Fase 2)](./RNF-04.md)

---

[← RNF-04: Esquema preparado para sincronización Offline-First (Fase 2)](./RNF-04.md) | [↑ Volver a Requisitos No Funcionales](./README.md) | [RNF-06: Arquitectura desacoplada y portable →](./RNF-06.md)
