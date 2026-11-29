[Arquitectura](./README.md) › **Capas y Estructura del Proyecto**

# Capas y Estructura del Proyecto

Para cumplir [RNF-06 — Arquitectura desacoplada y portable](../requisitos/no-funcionales/RNF-06.md), **Caronte** divide su código en **dos librerías/módulos principales** dentro de un mismo repositorio CMake:

## 1. `caronte_core` (C++20 puro — cero dependencias de Qt)

Es el cerebro de la aplicación. No incluye ni una sola cabecera de Qt (`QString`, `QObject`, etc.). Usa únicamente C++20 estándar (`std::string`, `std::vector`, `std::optional`, `int64_t`) y `sqlite3`.

- **`domain/`**:
  - Entidades: `User`, `Account`, `Category`, `Transaction`, `MonthlySpendingComparison`.
  - Validadores y reglas de negocio:
    - `RN-01`: saldo inicial opcional y cálculo exacto en `int64_t` (céntimos).
    - `RN-02`: lógica dual de traspasos (cuenta individual vs. vista global).
    - `RN-03`: borrado lógico (`deleted_at`).
    - `RN-04`: archivado de cuentas sin pérdida de historial.
    - `RN-05`: categorías neutras e integridad al eliminar.
- **`data/`**:
  - Gestión de conexión SQLite 3, migraciones versionadas (`migrations/`) y repositorios SQL con sentencias preparadas.
  - Exportación/importación CSV (`rapidcsv`) y Excel (`OpenXLSX`).
  - Copia de seguridad consistente usando la API oficial `sqlite3_backup` (`RF-26`, `RF-27`).

## 2. `caronte_ui` (Qt 6 / QML + Puente C++)

Se encarga exclusivamente de pintar la ventana de Windows, capturar eventos del usuario y mostrar gráficos.

- **`bridge/` (C++ con Qt):** `ViewModels` (`QObject`) y listas reactivas (`QAbstractListModel`) que traducen llamadas entre QML y `caronte_core`.
- **`qml/` (Qt Quick):** pantallas redimensionables (`Dashboard`, `Cuentas`, `Movimientos`, `Categorías`, `Control Mensual`, `Estadísticas`, `Ajustes/Datos`) y tema **Claro / Oscuro** (`RUI-01`, `RUI-02`).

---

## Estructura de carpetas prevista

```text
Caronte/
├── CMakeLists.txt               # Configuración raíz de compilación
├── docs/
│   ├── requisitos/              # Sistema navegable de requisitos (49 archivos)
│   └── arquitectura/            # Diseño técnico, SQL y dependencias
├── core/                        # Librería caronte_core (C++20 puro, sin Qt)
│   ├── CMakeLists.txt
│   ├── include/caronte/
│   │   ├── domain/              # Entidades y reglas RN-01..RN-06
│   │   ├── data/                # Repositorios SQLite, migraciones, backup
│   │   └── io/                  # Importación/exportación CSV y XLSX
│   └── src/
├── ui/                          # Ejecutable Caronte (Qt 6 + QML)
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── bridge/                  # ViewModels C++ <-> QML
│   └── qml/
│       ├── Main.qml
│       ├── theme/               # Modo claro y modo oscuro (RUI-02)
│       ├── components/          # Tarjetas, diálogos de confirmación, formularios
│       └── pages/               # Dashboard, Cuentas, Movimientos, Control Mensual, Gráficos
└── tests/                       # Tests unitarios Catch2 contra caronte_core
    ├── CMakeLists.txt
    ├── test_saldos_rn01.cpp
    ├── test_traspasos_rn02.cpp
    ├── test_categorias_rn05.cpp
    └── test_control_mensual.cpp
```

---

[← Arquitectura](./README.md) | [Esquema SQLite 3 (Explicado) →](./esquema-sqlite.md)
