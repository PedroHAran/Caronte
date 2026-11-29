[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-03**

# RNF-03 — Acceso directo sin login en local

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-03` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (V1) |
| **Prioridad** | Alta |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

En la versión 1.0 de uso local en Windows, la aplicación **no solicitará usuario, contraseña ni PIN** al abrirse, operando directamente bajo un perfil de usuario local creado automáticamente.

## Criterios de verificación

- [ ] Al abrir Caronte se accede directamente al panel principal sin pantallas de autenticación.

## Requisitos relacionados

- [P-04 — Preparada para el futuro desde el día 1](../principios/P-04.md)
- [RNF-05 — Esquema preparado para multiusuario y cuentas compartidas (Fase 3)](./RNF-05.md)

---

[← RNF-02: Persistencia local fiable con SQLite y transacciones ACID](./RNF-02.md) | [↑ Volver a Requisitos No Funcionales](./README.md) | [RNF-04: Esquema preparado para sincronización Offline-First (Fase 2) →](./RNF-04.md)
