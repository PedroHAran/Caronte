[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-06**

# RNF-06 — Arquitectura desacoplada y portable

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-06` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (V1) y futuras |
| **Prioridad** | Alta |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

La lógica de negocio (cálculo de saldos, regla de traspasos, presupuestos, validaciones) y la capa de persistencia deben estar claramente separadas de la interfaz gráfica.

Esto facilita:
- Pruebas automatizadas independientes de la UI.
- Mantenimiento sencillo y aprendizaje claro de la arquitectura.
- Reutilización del núcleo de negocio en la futura app móvil nativa y el futuro motor de sincronización.

## Criterios de verificación

- [ ] Las reglas `RN-01` a `RN-06` pueden verificarse mediante tests unitarios sin levantar la interfaz gráfica.

## Requisitos relacionados

- [P-02 — Fidelidad a los requisitos](../principios/P-02.md)
- [P-04 — Preparada para el futuro desde el día 1](../principios/P-04.md)
- [RNF-04 — Esquema preparado para sincronización Offline-First (Fase 2)](./RNF-04.md)
- [RNF-05 — Esquema preparado para multiusuario y cuentas compartidas (Fase 3)](./RNF-05.md)

---

[← RNF-05: Esquema preparado para multiusuario y cuentas compartidas (Fase 3)](./RNF-05.md) | [↑ Volver a Requisitos No Funcionales](./README.md) | [RNF-07: Rendimiento y fluidez local →](./RNF-07.md)
