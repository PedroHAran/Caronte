[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-03**

# RNF-03 — Primer arranque con nombre de usuario y acceso directo sin login

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-03` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (V1) |
| **Prioridad** | Alta |
| **Estado** | Aprobado (v1.1) |

---

## Descripción

En la versión 1.0 de uso local en Windows, **Caronte** no exige contraseña, PIN ni pantalla de inicio de sesión.

Sin embargo, **la primera vez que se inicia la aplicación** (cuando la base de datos es nueva y aún no existe ningún usuario), Caronte solicitará el **nombre de la persona que va a usar la aplicación** (obligatorio, no vacío) y lo guardará en `users.name` ([RNF-05](./RNF-05.md)). En todos los arranques posteriores, al existir ya ese usuario, accederá directamente al panel principal sin volver a pedirlo.

## Criterios de verificación

- [ ] En una base de datos nueva, Caronte solicita un nombre de usuario no vacío antes de mostrar el panel principal.
- [ ] En el segundo arranque y sucesivos, accede directamente al panel principal sin pedir nombre ni contraseña.

## Requisitos relacionados

- [P-04 — Preparada para el futuro desde el día 1](../principios/P-04.md)
- [RNF-05 — Esquema preparado para multiusuario y cuentas compartidas (Fase 3)](./RNF-05.md)

---

[← RNF-02: Persistencia local fiable con SQLite y transacciones ACID](./RNF-02.md) | [↑ Volver a Requisitos No Funcionales](./README.md) | [RNF-04: Esquema preparado para sincronización Offline-First (Fase 2) →](./RNF-04.md)
