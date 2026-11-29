[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-02**

# RNF-02 — Persistencia local fiable con SQLite y transacciones ACID

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-02` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (V1) |
| **Prioridad** | Crítica |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

Todos los datos financieros se almacenan en una base de datos local embebida **SQLite**, con claves foráneas activas (`PRAGMA foreign_keys = ON`) y **transacciones atómicas (ACID)** en todas las operaciones críticas (especialmente traspasos, importaciones masivas y restauraciones).

## Criterios de verificación

- [ ] Las restricciones de integridad referencial se aplican a nivel de base de datos.
- [ ] Un error intermedio durante una importación CSV realiza rollback completo sin dejar datos parciales.

## Requisitos relacionados

- [P-03 — Integridad contable estricta](../principios/P-03.md)
- [RF-10 — Registro de traspasos entre cuentas](../funcionales/movimientos/RF-10.md)
- [RF-25 — Importación de movimientos desde CSV](../funcionales/datos/RF-25.md)
- [RF-26 — Copia de seguridad completa (Backup)](../funcionales/datos/RF-26.md)
- [RF-27 — Restauración de copia de seguridad](../funcionales/datos/RF-27.md)
- [RNF-04 — Esquema preparado para sincronización Offline-First (Fase 2)](./RNF-04.md)

---

[← RNF-01: Funcionamiento 100 % offline](./RNF-01.md) | [↑ Volver a Requisitos No Funcionales](./README.md) | [RNF-03: Acceso directo sin login en local →](./RNF-03.md)
