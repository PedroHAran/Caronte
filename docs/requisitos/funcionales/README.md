[Índice Maestro](../README.md) › **Requisitos Funcionales**

# Requisitos Funcionales (RF)

Los requisitos funcionales de **Caronte** se organizan en 6 módulos temáticos. Cada requisito dispone de su propio archivo independiente para poder consultarlo o editarlo de forma aislada.

## Módulos

| Módulo | Rango | Descripción |
| :--- | :--- | :--- |
| [Gestión de Cuentas](./cuentas/README.md) | `RF-01` – `RF-05` (5) | Creación, edición, archivado y consulta de cuentas y saldos. |
| [Gestión de Categorías](./categorias/README.md) | `RF-06` – `RF-08` (3) | Catálogo neutro de categorías/etiquetas para organizar y filtrar movimientos. |
| [Registro y Gestión de Movimientos](./movimientos/README.md) | `RF-09` – `RF-14` (6) | Alta, edición, borrado seguro y búsqueda de ingresos, gastos y traspasos. |
| [Control Mensual y Media Histórica](./control-mensual/README.md) | `RF-15` – `RF-18` (4) | Seguimiento del gasto mensual y comparación automática frente a la media de meses anteriores. |
| [Panel, Gráficos y Estadísticas](./graficos/README.md) | `RF-19` – `RF-23` (5) | Dashboard principal, distribución por categorías, evolución de saldo y comparativa mensual. |
| [Importación, Exportación y Copias de Seguridad](./datos/README.md) | `RF-24` – `RF-27` (4) | Exportación CSV/Excel, importación CSV validada y backups completos. |

## Listado completo (`RF-01` – `RF-27`)

| ID | Módulo | Título | Prioridad |
| :--- | :--- | :--- | :--- |
| [RF-01](./cuentas/RF-01.md) | [Gestión de Cuentas](./cuentas/README.md) | Crear cuenta | Alta |
| [RF-02](./cuentas/RF-02.md) | [Gestión de Cuentas](./cuentas/README.md) | Editar cuenta | Media |
| [RF-03](./cuentas/RF-03.md) | [Gestión de Cuentas](./cuentas/README.md) | Archivar y desarchivar cuentas | Alta |
| [RF-04](./cuentas/RF-04.md) | [Gestión de Cuentas](./cuentas/README.md) | Resumen de cuentas y patrimonio total opcional | Alta |
| [RF-05](./cuentas/RF-05.md) | [Gestión de Cuentas](./cuentas/README.md) | Detalle individual de cuenta | Alta |
| [RF-06](./categorias/RF-06.md) | [Gestión de Categorías](./categorias/README.md) | Categorías iniciales mínimas | Alta |
| [RF-07](./categorias/RF-07.md) | [Gestión de Categorías](./categorias/README.md) | CRUD completo de categorías | Alta |
| [RF-08](./categorias/RF-08.md) | [Gestión de Categorías](./categorias/README.md) | Validación de unicidad de categorías | Media |
| [RF-09](./movimientos/RF-09.md) | [Registro y Gestión de Movimientos](./movimientos/README.md) | Registro rápido de ingresos y gastos en una cuenta | Crítica |
| [RF-10](./movimientos/RF-10.md) | [Registro y Gestión de Movimientos](./movimientos/README.md) | Registro de traspasos entre cuentas | Crítica |
| [RF-11](./movimientos/RF-11.md) | [Registro y Gestión de Movimientos](./movimientos/README.md) | Edición de movimientos | Alta |
| [RF-12](./movimientos/RF-12.md) | [Registro y Gestión de Movimientos](./movimientos/README.md) | Eliminación de movimientos con confirmación | Alta |
| [RF-13](./movimientos/RF-13.md) | [Registro y Gestión de Movimientos](./movimientos/README.md) | Búsqueda, filtrado y ordenación de movimientos | Alta |
| [RF-14](./movimientos/RF-14.md) | [Registro y Gestión de Movimientos](./movimientos/README.md) | Distinción visual de tipos de movimiento | Media |
| [RF-15](./control-mensual/RF-15.md) | [Control Mensual y Media Histórica](./control-mensual/README.md) | Control de gasto mensual | Alta |
| [RF-16](./control-mensual/RF-16.md) | [Control Mensual y Media Histórica](./control-mensual/README.md) | Cálculo automático de la media de meses anteriores | Alta |
| [RF-17](./control-mensual/RF-17.md) | [Control Mensual y Media Histórica](./control-mensual/README.md) | Indicadores visuales frente a la media histórica | Alta |
| [RF-18](./control-mensual/RF-18.md) | [Control Mensual y Media Histórica](./control-mensual/README.md) | Consulta histórica de meses anteriores | Media |
| [RF-19](./graficos/RF-19.md) | [Panel, Gráficos y Estadísticas](./graficos/README.md) | Panel principal (Dashboard) | Alta |
| [RF-20](./graficos/RF-20.md) | [Panel, Gráficos y Estadísticas](./graficos/README.md) | Gráfico de distribución por categorías | Alta |
| [RF-21](./graficos/RF-21.md) | [Panel, Gráficos y Estadísticas](./graficos/README.md) | Gráfico de evolución del saldo | Alta |
| [RF-22](./graficos/RF-22.md) | [Panel, Gráficos y Estadísticas](./graficos/README.md) | Comparativa mensual de ingresos vs. gastos | Media |
| [RF-23](./graficos/RF-23.md) | [Panel, Gráficos y Estadísticas](./graficos/README.md) | Coherencia estadística con la regla de traspasos | Crítica |
| [RF-24](./datos/RF-24.md) | [Importación, Exportación y Copias de Seguridad](./datos/README.md) | Exportación de datos a CSV y Excel (.xlsx) | Alta |
| [RF-25](./datos/RF-25.md) | [Importación, Exportación y Copias de Seguridad](./datos/README.md) | Importación de movimientos desde CSV | Alta |
| [RF-26](./datos/RF-26.md) | [Importación, Exportación y Copias de Seguridad](./datos/README.md) | Copia de seguridad completa (Backup) | Alta |
| [RF-27](./datos/RF-27.md) | [Importación, Exportación y Copias de Seguridad](./datos/README.md) | Restauración de copia de seguridad | Alta |

---

[↑ Volver al Índice Maestro](../README.md)
