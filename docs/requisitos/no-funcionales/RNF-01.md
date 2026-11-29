[Índice Maestro](../README.md) › [Requisitos No Funcionales](./README.md) › **RNF-01**

# RNF-01 — Funcionamiento 100 % offline

| Campo | Valor |
| :--- | :--- |
| **ID** | `RNF-01` |
| **Área** | Requisitos No Funcionales |
| **Fase** | Fase 1 (V1) y futuras |
| **Prioridad** | Crítica |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

La aplicación debe ejecutarse y ofrecer el 100 % de sus funcionalidades de V1 sin conexión a internet y sin requerir ningún servidor web o servicio remoto en ejecución.

## Criterios de verificación

- [ ] Pruebas de arranque, alta de cuentas/movimientos, gráficos y exportación con red desactivada funcionan sin errores.

## Requisitos relacionados

- [P-01 — Local-First (Cero dependencia de internet)](../principios/P-01.md)
- [RNF-02 — Persistencia local fiable con SQLite y transacciones ACID](./RNF-02.md)
- [RUI-01 — Ventana nativa redimensionable en Windows](../interfaz/RUI-01.md)

---

*(Inicio de sección)* | [↑ Volver a Requisitos No Funcionales](./README.md) | [RNF-02: Persistencia local fiable con SQLite y transacciones ACID →](./RNF-02.md)
