# Sistema de Requisitos — Caronte

> **Estado:** Aprobado v1.0 | **Total de requisitos individuales:** 50 documentos navegables
> Cada requisito vive en su propio archivo Markdown para permitir editarlo, versionarlo en Git y consultarlo de forma independiente.

---

## Mapa de Navegación

### Documentos de contexto, arquitectura y verificación
| Documento | Contenido |
| :--- | :--- |
| [Visión y Hoja de Ruta](./vision.md) | Objetivo de Caronte y evolución en Fases 1, 2 y 3 |
| [Modelo de Datos Conceptual](./modelo-datos.md) | Diagrama ER (Mermaid) preparado para V1 + sincronización y multiusuario |
| [Arquitectura y Stack Tecnológico](../arquitectura/README.md) | Diseño en capas C++20 + Qt 6 QML + SQLite 3, esquema SQL y dependencias |
| [Fuera de Alcance (V1)](./fuera-de-alcance.md) | Elementos expresamente excluidos de la versión 1.0 |
| [Criterios de Aceptación](./criterios-aceptacion.md) | Checklist de fidelidad enlazada requisito a requisito |

### Catálogo de requisitos por categoría
| Categoría | Índice | Cantidad | Rango |
| :--- | :--- | :---: | :--- |
| **Principios Inmutables** | [principios/README.md](./principios/README.md) | 4 | [`P-01`](./principios/P-01.md) – [`P-04`](./principios/P-04.md) |
| **Reglas de Negocio** | [reglas-negocio/README.md](./reglas-negocio/README.md) | 6 | [`RN-01`](./reglas-negocio/RN-01.md) – [`RN-06`](./reglas-negocio/RN-06.md) |
| **Requisitos Funcionales** | [funcionales/README.md](./funcionales/README.md) | 27 | [`RF-01`](./funcionales/cuentas/RF-01.md) – [`RF-27`](./funcionales/datos/RF-27.md) |
| **Interfaz y UX** | [interfaz/README.md](./interfaz/README.md) | 5 | [`RUI-01`](./interfaz/RUI-01.md) – [`RUI-05`](./interfaz/RUI-05.md) |
| **Requisitos No Funcionales** | [no-funcionales/README.md](./no-funcionales/README.md) | 8 | [`RNF-01`](./no-funcionales/RNF-01.md) – [`RNF-08`](./no-funcionales/RNF-08.md) |

---

## Acceso rápido por módulo funcional

- **Gestión de Cuentas:** [Índice](./funcionales/cuentas/README.md) — [`RF-01`](./funcionales/cuentas/RF-01.md) · [`RF-02`](./funcionales/cuentas/RF-02.md) · [`RF-03`](./funcionales/cuentas/RF-03.md) · [`RF-04`](./funcionales/cuentas/RF-04.md) · [`RF-05`](./funcionales/cuentas/RF-05.md)
- **Gestión de Categorías:** [Índice](./funcionales/categorias/README.md) — [`RF-06`](./funcionales/categorias/RF-06.md) · [`RF-07`](./funcionales/categorias/RF-07.md) · [`RF-08`](./funcionales/categorias/RF-08.md)
- **Movimientos (Ingresos, Gastos y Traspasos):** [Índice](./funcionales/movimientos/README.md) — [`RF-09`](./funcionales/movimientos/RF-09.md) · [`RF-10`](./funcionales/movimientos/RF-10.md) · [`RF-11`](./funcionales/movimientos/RF-11.md) · [`RF-12`](./funcionales/movimientos/RF-12.md) · [`RF-13`](./funcionales/movimientos/RF-13.md) · [`RF-14`](./funcionales/movimientos/RF-14.md)
- **Control Mensual y Media Histórica:** [Índice](./funcionales/control-mensual/README.md) — [`RF-15`](./funcionales/control-mensual/RF-15.md) · [`RF-16`](./funcionales/control-mensual/RF-16.md) · [`RF-17`](./funcionales/control-mensual/RF-17.md) · [`RF-18`](./funcionales/control-mensual/RF-18.md)
- **Panel, Gráficos y Estadísticas:** [Índice](./funcionales/graficos/README.md) — [`RF-19`](./funcionales/graficos/RF-19.md) · [`RF-20`](./funcionales/graficos/RF-20.md) · [`RF-21`](./funcionales/graficos/RF-21.md) · [`RF-22`](./funcionales/graficos/RF-22.md) · [`RF-23`](./funcionales/graficos/RF-23.md)
- **Importación, Exportación y Copias de Seguridad:** [Índice](./funcionales/datos/README.md) — [`RF-24`](./funcionales/datos/RF-24.md) · [`RF-25`](./funcionales/datos/RF-25.md) · [`RF-26`](./funcionales/datos/RF-26.md) · [`RF-27`](./funcionales/datos/RF-27.md)

---

## Cómo editar o añadir requisitos

1. Localiza el archivo individual del requisito (por ejemplo, `docs/requisitos/reglas-negocio/RN-02.md`).
2. Edita únicamente ese archivo y haz un commit en Git describiendo el cambio (ej. `docs(requisitos): actualizar RN-02`).
3. Si añades un requisito nuevo, crea su archivo con el siguiente ID disponible y enlázalo en el `README.md` de su sección/módulo y en este índice.
