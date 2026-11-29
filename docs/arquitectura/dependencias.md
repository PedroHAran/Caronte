[Arquitectura](./README.md) › **Dependencias e Instalación en Windows**

# Dependencias, Scripts de Entorno y Distribución del `.exe`

## 1. Usuario final vs. Entorno de desarrollo (Distinción clave)

- **Usuario final (quien ejecuta `Caronte.exe`):** **NO tiene que instalar nada** (ni MSYS2, ni CMake, ni Qt, ni SQLite). Al generar la versión de distribución (*release*) de Windows usaremos **`windeployqt6`** junto con las DLLs de runtime necesarias (`libstdc++`, `libgcc`, `libwinpthread`, `libsqlite3` y plugins QML de Qt 6) para entregar una **carpeta/instalador 100 % autocontenido** que funcione en cualquier Windows 10/11 con un doble clic.
- **Desarrollador (quien compila Caronte desde el código fuente):** necesita el compilador C++20, CMake, Ninja, Qt 6 y las cabeceras de SQLite 3.

---

## 2. Comprobador e instalador automático para desarrollo (`scripts/`)

Caronte incluye scripts listos para verificar tu entorno e instalar lo que falte en un solo paso (ver [scripts/README.md](../../scripts/README.md)):

- **Comprobar qué tienes instalado (y lanzar el instalador si falta algo):**
  ```powershell
  powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1
  ```
- **Comprobar en modo solo lectura (sin instalar ni preguntar):**
  ```powershell
  powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1 -CheckOnly
  ```
- **Instalar automáticamente todo lo necesario (MSYS2 UCRT64 + C++20 + CMake + Ninja + Qt 6 + SQLite 3):**
  ```powershell
  powershell -ExecutionPolicy Bypass -File .\scripts\install-dev-deps.ps1
  ```

---

## 3. Estado detectado inicialmente en tu equipo (29/11/2026)

| Herramienta | Estado inicial | Notas |
| :--- | :---: | :--- |
| **Git** | Instalado | Configurado con tu usuario (`PedroHAran`) |
| **winget** | Instalado | Usado por `install-dev-deps.ps1` para instalar MSYS2 |
| **Compilador C++20 (`g++` / `cl`)** | Pendiente | Lo instala `install-dev-deps.ps1` |
| **CMake + Ninja** | Pendiente | Lo instala `install-dev-deps.ps1` |
| **Qt 6 (Base, Quick/QML, SVG, Charts)** | Pendiente | Lo instala `install-dev-deps.ps1` |
| **SQLite 3 (headers/lib)** | Pendiente | Lo instala `install-dev-deps.ps1` |

---

## 4. Alternativa manual: Qt Online Installer

Si en lugar de MSYS2 prefieres el instalador gráfico oficial de Qt (con el IDE Qt Creator y soporte integrado de kits Android para Fase 2):
1. Descarga **Qt Online Installer** desde [qt.io/download-qt-installer-oss](https://www.qt.io/download-qt-installer-oss) (requiere cuenta gratuita de Qt).
2. Selecciona **Qt 6.8 LTS** (`MinGW 64-bit` + `Qt Charts`), **CMake**, **Ninja** y **MinGW 64-bit**.

---

## 5. Dependencias C++ del proyecto (gestionadas automáticamente por CMake)

No hace falta instalarlas manualmente; **CMake `FetchContent`** las descarga y compila automáticamente al configurar el proyecto:

| Librería | Uso en Caronte | Requisitos cubiertos | Licencia |
| :--- | :--- | :--- | :--- |
| **SQLite 3** | Base de datos local embebida | [RNF-02](../requisitos/no-funcionales/RNF-02.md), [RNF-04](../requisitos/no-funcionales/RNF-04.md) | Dominio público |
| **Catch2 v3** | Framework de pruebas unitarias C++20 | [P-02](../requisitos/principios/P-02.md), [RNF-06](../requisitos/no-funcionales/RNF-06.md) | BSL-1.0 |
| **OpenXLSX** | Generación de archivos Excel (`.xlsx`) | [RF-24](../requisitos/funcionales/datos/RF-24.md) | BSD-3-Clause |
| **rapidcsv** | Lectura y escritura CSV (header-only) | [RF-24](../requisitos/funcionales/datos/RF-24.md), [RF-25](../requisitos/funcionales/datos/RF-25.md) | BSD-3-Clause |

> **Nota sobre licencias de Qt 6:** `Qt Core`, `Qt Gui`, `Qt Quick` y `Qt Quick Controls` tienen licencia **LGPLv3**. `Qt Charts` / `Qt Graphs` tienen licencia **GPLv3** (100 % gratuita para uso personal y proyectos open source). Si algún día se distribuyera Caronte como producto comercial cerrado, los gráficos 2D pueden dibujarse con `Qt Quick Shapes / Canvas` (LGPLv3).

---

[← Esquema SQLite 3](./esquema-sqlite.md) | [↑ Arquitectura](./README.md) | [Scripts de Entorno →](../../scripts/README.md)
