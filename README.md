# Caronte

Aplicación de escritorio para Windows orientada a la gestión de cuentas de dinero personales con arquitectura **Local-First (100 % offline)** desarrollada en **C++20 + Qt 6 (QML) + SQLite 3**, preparada para evolucionar hacia sincronización en la nube, aplicación móvil nativa y cuentas compartidas.

> *Como el barquero del inframundo que llevaba las cuentas de quienes cruzaban el río, **Caronte** mantiene tus cuentas siempre exactas y bajo tu control.*

## Documentación, Requisitos y Arquitectura

Todo el alcance funcional, contable y técnico del proyecto está documentado de forma modular y navegable:

- **[Índice Maestro de Requisitos](./docs/requisitos/README.md)** (49 requisitos individuales)
- **[Arquitectura y Stack Tecnológico](./docs/arquitectura/README.md)** (C++20 + Qt 6 QML + SQLite 3)
  - [Capas y Estructura del Proyecto](./docs/arquitectura/capas-y-estructura.md)
  - [Esquema SQLite 3 (Explicado)](./docs/arquitectura/esquema-sqlite.md)
  - [Dependencias y Distribución Autocontenida del `.exe`](./docs/arquitectura/dependencias.md)
- **[Scripts de Entorno de Desarrollo](./scripts/README.md)** (`check-dev-env.ps1` e `install-dev-deps.ps1`)
- [Reglas de Negocio](./docs/requisitos/reglas-negocio/README.md)
- [Modelo de Datos Conceptual](./docs/requisitos/modelo-datos.md)
- [Criterios de Aceptación (Checklist V1)](./docs/requisitos/criterios-aceptacion.md)

## Comprobación rápida del entorno de desarrollo

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1
```

## Estado del proyecto

- [x] Definición y aprobación de requisitos v1.0 (sistema modular navegable).
- [x] Selección de stack tecnológico y diseño de arquitectura (`C++20 + Qt 6 QML + SQLite 3`).
- [x] Scripts de comprobación e instalación automática de dependencias de desarrollo (`scripts/`).
- [ ] Implementación de la Versión 1.0 (Windows Local-First) y empaquetado autocontenido (`Caronte.exe`).
