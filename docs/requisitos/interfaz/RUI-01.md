[Índice Maestro](../README.md) › [Requisitos de Interfaz y UX](./README.md) › **RUI-01**

# RUI-01 — Ventana nativa redimensionable en Windows

| Campo | Valor |
| :--- | :--- |
| **ID** | `RUI-01` |
| **Área** | Requisitos de Interfaz y UX |
| **Fase** | Fase 1 (V1) |
| **Prioridad** | Crítica |
| **Estado** | Aprobado (v1.0) |

---

## Descripción

**Caronte** debe ejecutarse como una **aplicación de escritorio propia de Windows** con su propia ventana (sin depender de un navegador web).

La ventana debe ser libremente **redimensionable** (permitiendo usarla tanto en tamaño compacto junto a otras ventanas como maximizada), adaptando su maquetación visual sin desbordamientos ni elementos cortados.

## Criterios de verificación

- [ ] La aplicación se abre en ventana propia de Windows sin barras de navegador.
- [ ] Al reducir o ampliar el tamaño de la ventana, los menús, tablas y gráficos se reajustan limpiamente.

## Requisitos relacionados

- [P-01 — Local-First (Cero dependencia de internet)](../principios/P-01.md)
- [RNF-01 — Funcionamiento 100 % offline](../no-funcionales/RNF-01.md)
- [RUI-02 — Modo claro y modo oscuro](./RUI-02.md)
- [RUI-03 — Agilidad en el registro diario y soporte de teclado](./RUI-03.md)

---

*(Inicio de sección)* | [↑ Volver a Requisitos de Interfaz y UX](./README.md) | [RUI-02: Modo claro y modo oscuro →](./RUI-02.md)
