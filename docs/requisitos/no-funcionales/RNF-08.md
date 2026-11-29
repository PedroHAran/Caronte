[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-08**

# RNF-08 — Stack tecnológico y arquitectura acordados (C++20 + Qt 6 QML + SQLite 3)

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-08` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (V1) y futuras |
| **Prioridad** | Crítica |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

Se acuerda implementar **Caronte** sobre el siguiente stack tecnológico oficial:

- **Lenguaje principal y núcleo de negocio (`caronte_core`):** **C++20** estándar puro, completamente desacoplado de la interfaz gráfica.
- **Interfaz gráfica (`caronte_ui`):** **Qt 6 (Qt Quick / QML)** con puente C++ (`QObject` / modelos Qt), proporcionando ventana nativa redimensionable en Windows, modo claro/oscuro, gráficos y capacidad de compilación futura a Android/iOS.
- **Base de datos local:** **SQLite 3** mediante SQL directo con sentencias preparadas, claves foráneas activas y transacciones ACID.
- **Sistema de compilación y pruebas:** **CMake + Ninja** y **Catch2 v3** para pruebas unitarias automatizadas de `caronte_core`.

Todos los detalles técnicos, estructura de carpetas, esquema SQL explicado y dependencias se encuentran documentados en [Arquitectura de Caronte](../../arquitectura/README.md).

## Criterios de verificación

- [ ] El núcleo `caronte_core` compila y ejecuta sus tests unitarios en C++20 sin depender de librerías gráficas de Qt.
- [ ] La interfaz gráfica de Windows está implementada en Qt 6 (Qt Quick / QML) conectada al núcleo C++.
- [ ] La persistencia utiliza SQLite 3 con el esquema definido en [esquema-sqlite.md](../../arquitectura/esquema-sqlite.md).
- [ ] El proyecto se construye de forma reproducible con CMake.

## Requisitos relacionados

- [P-01 — Local-First (Cero dependencia de internet)](../principios/P-01.md)
- [P-04 — Preparada para el futuro desde el día 1](../principios/P-04.md)
- [RUI-01 — Ventana nativa redimensionable en Windows](../interfaz/RUI-01.md)
- [RNF-02 — Persistencia local fiable con SQLite y transacciones ACID](./RNF-02.md)
- [RNF-04 — Esquema preparado para sincronización Offline-First (Fase 2)](./RNF-04.md)
- [RNF-06 — Arquitectura desacoplada y portable](./RNF-06.md)
- [Arquitectura de Caronte](../../arquitectura/README.md)

---

[← RNF-07: Rendimiento y fluidez local](./RNF-07.md) | [↑ Volver a Requisitos No Funcionales](./README.md) | *(Fin de sección)*
