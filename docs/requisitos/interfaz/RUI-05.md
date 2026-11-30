[Índice Maestro](../README.md) › [Requisitos de Interfaz y UX](./README.md) › **RUI-05**

# RUI-05 — Botón y sección de Ajustes

| Campo | Valor |
| :--- | :--- |
| **ID** | `RUI-05` |
| **Área** | Requisitos de Interfaz y UX |
| **Fase** | Fase 1 (V1) |
| **Prioridad** | Alta |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

La interfaz debe incluir un **botón de Ajustes** claramente accesible en la navegación (tanto en modo ventana ancha como en modo ventana compacta) que abra la vista de **Ajustes** de la aplicación.

En esta sección se centralizan las preferencias de configuración de **Caronte**, evitando recargar la ventana principal:
- **Tema visual ([RUI-02](./RUI-02.md)):** selector **Sistema / Claro / Oscuro** (ubicado exclusivamente dentro de Ajustes, no en la barra ni ventana principal).

## Criterios de verificación

- [ ] Existe un botón **Ajustes** accesible tanto en modo ventana ancha como en ventana estrecha.
- [ ] El selector de tema (`Sistema`, `Claro`, `Oscuro`) aparece dentro de **Ajustes** y **no** se muestra en la pantalla/barra principal.
- [ ] Al cambiar el tema dentro de Ajustes, toda la aplicación se actualiza al instante y persiste la preferencia.

## Requisitos relacionados

- [RUI-01 — Ventana nativa redimensionable en Windows](./RUI-01.md)
- [RUI-02 — Modo claro y modo oscuro](./RUI-02.md)
- [RUI-04 — Idioma Español (España) y claridad visual](./RUI-04.md)

---

[← RUI-04: Idioma Español (España) y claridad visual](./RUI-04.md) | [↑ Volver a Requisitos de Interfaz y UX](./README.md) | *(Fin de sección)*
