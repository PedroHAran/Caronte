[Portada de Caronte](../../README.md) › [Sistema de Requisitos](../requisitos/README.md) › **Arquitectura**

# Arquitectura de Caronte — C++20 + Qt 6 (QML) + SQLite 3

> **Requisito vinculado:** [RNF-08 — Stack tecnológico y arquitectura acordados](../requisitos/no-funcionales/RNF-08.md)

## Resumen del Stack Elegido

| Capa | Tecnología | Motivo |
| :--- | :--- | :--- |
| **Lenguaje y núcleo (`caronte_core`)** | **C++20** | Máximo control, rendimiento nativo y núcleo 100 % reutilizable entre Windows y futuro móvil. |
| **Interfaz gráfica (`caronte_ui`)** | **Qt 6 (Qt Quick / QML)** | Ventana nativa redimensionable en Windows, modo claro/oscuro, gráficos y compilación futura a Android/iOS. |
| **Base de datos local** | **SQLite 3** | Archivo único local 100 % offline, transacciones ACID y consultas SQL claras y transparentes. |
| **Build system** | **CMake + Ninja** | Estándar moderno en C++ y Qt 6, reproducible en cualquier entorno. |
| **Pruebas automatizadas** | **Catch2 v3** | Tests unitarios rápidos en C++20 para verificar cada regla contable (`RN-01` – `RN-06`). |

---

## Diagrama de Capas

```mermaid
flowchart TD
    UI["Interfaz Grafica - Qt 6 / QML (caronte_ui)"]
    BRIDGE["Puente Qt C++ (ViewModels / QAbstractListModel)"]
    DOMAIN["Nucleo Financiero Puro - C++20 (caronte_core/domain)"]
    DATA["Persistencia y Exportacion - C++20 (caronte_core/data)"]
    DB[("SQLite 3 Local - caronte.db")]
    SYNC["Futuro Motor de Sincronizacion Offline-First (Fase 2)"]

    UI --> BRIDGE
    BRIDGE --> DOMAIN
    DOMAIN --> DATA
    DATA --> DB
    SYNC -.-> DATA
```

---

## Documentos de Arquitectura

| Documento | Contenido |
| :--- | :--- |
| [Capas y Estructura del Proyecto](./capas-y-estructura.md) | Organización de carpetas, responsabilidades de `caronte_core` vs `caronte_ui` y portabilidad a Fase 2 |
| [Esquema SQLite 3 (Explicado paso a paso)](./esquema-sqlite.md) | Tablas SQL, índices, PRAGMAs y consultas clave explicadas en detalle (`RN-01`, `RN-02`, `RF-15`) |
| [Dependencias e Instalación en Windows](./dependencias.md) | Estado actual de tu PC, qué falta instalar (MSYS2 vs Qt Online Installer) y librerías CMake |

---

[↑ Volver al Índice de Requisitos](../requisitos/README.md) | [Capas y Estructura →](./capas-y-estructura.md)
