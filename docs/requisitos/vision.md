[Índice Maestro](./README.md) › **Visión y Hoja de Ruta**

# Visión y Hoja de Ruta de Caronte

**Caronte** es una aplicación de escritorio para Windows diseñada para gestionar cuentas de dinero personales de forma sencilla, rápida y **100 % offline (Local-First)**, sin depender en ningún momento de internet ni de un servidor remoto.

## Evolución prevista por fases

### Fase 1 — Versión 1.0 (Alcance actual)
- Aplicación de escritorio nativa para Windows con ventana redimensionable ([RUI-01](./interfaz/RUI-01.md)).
- Base de datos local SQLite ([RNF-02](./no-funcionales/RNF-02.md)), funcionamiento 100 % sin conexión ([P-01](./principios/P-01.md), [RNF-01](./no-funcionales/RNF-01.md)).
- Usuario individual sin login en local ([RNF-03](./no-funcionales/RNF-03.md)) y moneda Euro (`EUR`, [RN-06](./reglas-negocio/RN-06.md)).
- Cuentas múltiples con saldo inicial opcional y archivado seguro ([Cuentas](./funcionales/cuentas/README.md)).
- Categorías neutras editables con 3 iniciales: Vivienda, Comida y Nómina ([Categorías](./funcionales/categorias/README.md)).
- Ingresos, gastos y traspasos entre cuentas con regla dual cuenta/global ([Movimientos](./funcionales/movimientos/README.md), [RN-02](./reglas-negocio/RN-02.md)).
- Control de gasto mensual frente a la media histórica, panel con gráficos e importación/exportación y backups ([Control Mensual](./funcionales/control-mensual/README.md), [Gráficos](./funcionales/graficos/README.md), [Datos](./funcionales/datos/README.md)).
- Modo claro y modo oscuro ([RUI-02](./interfaz/RUI-02.md)).

### Fase 2 — Sincronización y Aplicación Móvil Nativa (Futuro)
- Sincronización automática *offline-first* a través de la nube: todos los cambios se guardan primero en local y se suben/descargan cuando haya conexión ([P-04](./principios/P-04.md), [RNF-04](./no-funcionales/RNF-04.md)).
- Aplicación móvil nativa independiente con su propia base de datos local sincronizable.

### Fase 3 — Multiusuario y Cuentas Compartidas (Futuro)
- Activación de autenticación de usuarios y soporte para compartir cuentas concretas entre varias personas (ej. pareja o familia) ([RNF-05](./no-funcionales/RNF-05.md)).
- Posibles ampliaciones opcionales (multimoneda, movimientos recurrentes).

---

[↑ Volver al Índice Maestro](./README.md) | [Ver Modelo de Datos →](./modelo-datos.md)
