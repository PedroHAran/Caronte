[Portada de Caronte](../README.md) › [Dependencias](../docs/arquitectura/dependencias.md) › **Scripts de Entorno**

# Scripts de Entorno de Desarrollo — Caronte

Estos scripts permiten comprobar e instalar de forma automática todo lo necesario para **desarrollar y compilar** Caronte en Windows.

> **Importante sobre el usuario final:** la persona que únicamente vaya a ejecutar `Caronte.exe` **no necesita ejecutar estos scripts ni instalar ninguna dependencia**, ya que el paquete final de Windows incluirá todas las DLLs necesarias de Qt, C++ y SQLite (`windeployqt6`).

## Scripts disponibles

| Script | Propósito |
| :--- | :--- |
| [`check-dev-env.ps1`](./check-dev-env.ps1) | Comprueba Git, C++20 (`g++`/`cl`), CMake, Ninja, Qt 6 (Base, Quick/QML, SVG, Charts) y SQLite 3. Si falta algo, pregunta si deseas lanzar automáticamente `install-dev-deps.ps1`. |
| [`install-dev-deps.ps1`](./install-dev-deps.ps1) | Instala MSYS2 (vía `winget` si no está), instala el toolchain UCRT64 (`g++`, `cmake`, `ninja`, `qt6`, `sqlite3`, `pkgconf`), configura el `PATH` del usuario y vuelve a ejecutar el comprobador. |

## Uso rápido desde PowerShell (en la raíz de `Caronte`)

### 1. Comprobar entorno (y ofrecer instalación automática si falta algo)
```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1
```

### 2. Comprobar únicamente sin instalar nada (modo solo lectura / CI)
```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1 -CheckOnly
```

### 3. Comprobar e instalar automáticamente sin preguntar si falta algo
```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\check-dev-env.ps1 -AutoInstall
```

### 4. Ejecutar directamente el instalador
```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\install-dev-deps.ps1
```

---

[↑ Volver a Portada](../README.md) | [Ver Dependencias y Despliegue →](../docs/arquitectura/dependencias.md)
