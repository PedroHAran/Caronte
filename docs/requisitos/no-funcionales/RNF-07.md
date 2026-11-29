[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-07**

# RNF-07 — Rendimiento y fluidez local

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-07` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (V1) |
| **Prioridad** | Media |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

La aplicación debe arrancar con rapidez y ofrecer respuestas prácticamente instantáneas (`< 200 ms` en navegación, búsquedas, filtros y recálculo de gráficos) incluso con decenas de miles de movimientos locales, apoyándose en índices adecuados en SQLite.

## Criterios de verificación

- [ ] Existen índices SQLite sobre fechas, cuentas, categorías y `deleted_at`.
- [ ] La interfaz no se congela al consultar o filtrar historiales amplios.

## Requisitos relacionados

- [RF-13 — Búsqueda, filtrado y ordenación de movimientos](../funcionales/movimientos/RF-13.md)
- [RF-19 — Panel principal (Dashboard)](../funcionales/graficos/RF-19.md)
- [RF-21 — Gráfico de evolución del saldo](../funcionales/graficos/RF-21.md)
- [RNF-02 — Persistencia local fiable con SQLite y transacciones ACID](./RNF-02.md)
- [RNF-08 — Stack tecnológico y arquitectura acordados (C++20 + Qt 6 QML + SQLite 3)](./RNF-08.md)

---

[← RNF-06: Arquitectura desacoplada y portable](./RNF-06.md) | [↑ Volver a Requisitos No Funcionales](./README.md) | [RNF-08: Stack tecnológico y arquitectura acordados (C++20 + Qt 6 QML + SQLite 3) →](./RNF-08.md)
