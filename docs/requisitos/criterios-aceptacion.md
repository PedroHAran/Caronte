[Índice Maestro](./README.md) › **Criterios de Aceptación (Checklist V1)**

# Criterios de Aceptación — Checklist de Fidelidad (V1)

**Caronte** se considerará fiel a sus requisitos únicamente cuando supere todas las comprobaciones siguientes:

- [ ] Arranca en su propia ventana redimensionable en Windows **sin conexión a internet**, pide el nombre de usuario únicamente en el primer arranque y en arranques posteriores entra directo sin login ([P-01](./principios/P-01.md), [RUI-01](./interfaz/RUI-01.md), [RNF-01](./no-funcionales/RNF-01.md), [RNF-03](./no-funcionales/RNF-03.md)).
- [ ] En una base de datos nueva aparecen exactamente las 3 categorías iniciales (**Vivienda**, **Comida**, **Nómina**), neutras, con color e icono aleatorios configurables, editables y eliminables (al eliminarlas, los movimientos asociados pasan a "sin categoría") ([RN-05](./reglas-negocio/RN-05.md), [RF-06](./funcionales/categorias/RF-06.md), [RF-07](./funcionales/categorias/RF-07.md)).
- [ ] Permite crear cuentas sin campo `type` (nombre obligatorio, saldo inicial opcional por defecto `0,00 €`, color e icono aleatorios configurables y notas opcionales), editarlas y archivarlas conservando su historial ([RN-01](./reglas-negocio/RN-01.md), [RN-04](./reglas-negocio/RN-04.md), [RF-01](./funcionales/cuentas/RF-01.md), [RF-03](./funcionales/cuentas/RF-03.md)).
- [ ] El patrimonio total suma únicamente cuentas activas y permanece oculto por defecto en la pantalla principal con opción para activarlo ([RF-04](./funcionales/cuentas/RF-04.md), [RF-19](./funcionales/graficos/RF-19.md)).
- [ ] Permite crear, editar y eliminar (con confirmación) ingresos, gastos y traspasos con categoría siempre opcional, indicando en cada movimiento de cuenta si es **Ingreso** (suma) o **Gasto** (resta) ([RN-03](./reglas-negocio/RN-03.md), [RF-09](./funcionales/movimientos/RF-09.md), [RF-10](./funcionales/movimientos/RF-10.md), [RF-11](./funcionales/movimientos/RF-11.md), [RF-12](./funcionales/movimientos/RF-12.md)).
- [ ] Al registrar un traspaso de `100,00 €` de Nómina a Ahorro ([RN-02](./reglas-negocio/RN-02.md), [RF-10](./funcionales/movimientos/RF-10.md), [RF-23](./funcionales/graficos/RF-23.md)):
  - En la vista de **Nómina** aparece como salida de `-100,00 €` y reduce su saldo en `100,00 €`.
  - En la vista de **Ahorro** aparece como entrada de `+100,00 €` y aumenta su saldo en `100,00 €`.
  - En la vista **Global** NO suma a gastos globales, NO suma a ingresos globales y el patrimonio total permanece idéntico.
- [ ] El control mensual compara el gasto del mes (total y por categoría) frente a la media de meses anteriores con gasto (ignorando meses sin gasto) y clasifica correctamente en `NoBaseline`, `Normal`, `Warning` y `Exceeded` ([RF-15](./funcionales/control-mensual/RF-15.md), [RF-16](./funcionales/control-mensual/RF-16.md), [RF-17](./funcionales/control-mensual/RF-17.md), [RF-18](./funcionales/control-mensual/RF-18.md)).
- [ ] Los gráficos (categorías, evolución de saldo global/por cuenta y comparativa mensual) se actualizan al instante y respetan `RN-02` ([RF-19](./funcionales/graficos/RF-19.md), [RF-20](./funcionales/graficos/RF-20.md), [RF-21](./funcionales/graficos/RF-21.md), [RF-22](./funcionales/graficos/RF-22.md), [RF-23](./funcionales/graficos/RF-23.md)).
- [ ] Exporta correctamente a CSV/Excel, importa CSV con validación previa y permite realizar y restaurar copias de seguridad completas ([RF-24](./funcionales/datos/RF-24.md), [RF-25](./funcionales/datos/RF-25.md), [RF-26](./funcionales/datos/RF-26.md), [RF-27](./funcionales/datos/RF-27.md)).
- [ ] Permite cambiar entre modo claro y modo oscuro sin defectos visuales y recuerda la selección al reiniciar ([RUI-02](./interfaz/RUI-02.md)).
- [ ] La base de datos almacena UUIDs, timestamps UTC, `deleted_at`, `currency` y `user_id` en todas las tablas previstas ([P-04](./principios/P-04.md), [RNF-02](./no-funcionales/RNF-02.md), [RNF-04](./no-funcionales/RNF-04.md), [RNF-05](./no-funcionales/RNF-05.md)).

---

[← Fuera de Alcance](./fuera-de-alcance.md) | [↑ Índice Maestro](./README.md)
