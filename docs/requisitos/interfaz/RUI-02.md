[Índice Maestro](../README.md) › [Requisitos de Interfaz y UX](./README.md) › **RUI-02**

# RUI-02 — Modo claro y modo oscuro

| Campo | Valor |
| :--- | :--- |
| **ID** | `RUI-02` |
| **Área** | Requisitos de Interfaz y UX |
| **Fase** | Fase 1 (V1) |
| **Prioridad** | Alta |
| **Estado** | Aprobado (v1.1) |

---

## Descripción

La interfaz debe soportar de forma nativa:
- **Modo claro**
- **Modo oscuro**
- Opción de **seguir el tema del sistema operativo**.

El selector de tema se ubica dentro de la sección **Ajustes** ([RUI-05](./RUI-05.md)) y **no** aparece directamente en la ventana principal. El cambio debe aplicarse al instante en todas las pantallas y gráficos, y la preferencia debe quedar guardada en local al reiniciar.

## Criterios de verificación

- [ ] El cambio entre **Sistema**, **Claro** y **Oscuro** se realiza desde **Ajustes** ([RUI-05](./RUI-05.md)) y no ocupa espacio en la ventana principal.
- [ ] Todas las pantallas, formularios, modales y gráficos mantienen buen contraste en modo claro y modo oscuro.
- [ ] Al cerrar y volver a abrir Caronte, se conserva el tema elegido por el usuario.

## Requisitos relacionados

- [RUI-01 — Ventana nativa redimensionable en Windows](./RUI-01.md)
- [RUI-04 — Idioma Español (España) y claridad visual](./RUI-04.md)
- [RUI-05 — Botón y sección de Ajustes](./RUI-05.md)
- [RF-14 — Distinción visual de tipos de movimiento](../funcionales/movimientos/RF-14.md)
- [RF-17 — Indicadores visuales frente a la media histórica](../funcionales/control-mensual/RF-17.md)

---

[← RUI-01: Ventana nativa redimensionable en Windows](./RUI-01.md) | [↑ Volver a Requisitos de Interfaz y UX](./README.md) | [RUI-03: Agilidad en el registro diario y soporte de teclado →](./RUI-03.md)
