# Reglas del Proyecto — Caronte

Este archivo define restricciones obligatorias para cualquier agente que trabaje en el repositorio **Caronte**.

## 1. Fidelidad estricta a `docs/requisitos/` (Regla de aprobación previa)

El sistema navegable en `docs/requisitos/` es la única fuente de verdad del proyecto ([P-02](./docs/requisitos/principios/P-02.md)).

- **Prohibido añadir elementos no especificados:** Antes de añadir cualquier campo de datos, campo de entrada de usuario, opción seleccionable, estado, etiqueta visible, columna SQL de dominio o funcionalidad nueva en el código o la interfaz, comprueba si aparece de forma **específica y explícita** en `docs/requisitos/`.
- **Preguntar siempre antes de implementar lo que falte:** Si quieres introducir algo que no esté explícitamente definido en `docs/requisitos/` (por ejemplo, un campo "nombre de usuario" cuando ningún requisito indica que el usuario deba introducir su nombre, o estados/opciones nuevas para un dato), **NO lo añadas al código**. Debes detenerte y preguntarle al usuario mostrando claramente:
  1. **Qué quieres añadir** (dato, campo, valores/opciones posibles o comportamiento exacto).
  2. **Qué requisito propones crear o modificar** (ID y archivo concreto dentro de `docs/requisitos/`).
- **Orden obligatorio tras aprobación:** Solo cuando el usuario confirme explícitamente la propuesta:
  1. Actualiza o crea primero el archivo del requisito correspondiente en `docs/requisitos/` (manteniendo actualizados los índices y enlaces si es un archivo nuevo).
  2. Implementa el cambio en el código.

## 2. Trazabilidad y explicación didáctica en cada entrega de código

Cada vez que se añada o modifique código en Caronte, la respuesta al usuario debe incluir:
- **Requisito(s) cubierto(s):** ID explícito (`RF-XX`, `RN-XX`, `RUI-XX`, `RNF-XX`) de cada pieza añadida (incluyendo comentarios breves de trazabilidad en el código cuando aporte claridad).
- **Ficheros añadidos o modificados.**
- **Conceptos técnicos utilizados:** explicación breve de las construcciones relevantes de C++20, SQLite/SQL, CMake o Qt 6/QML empleadas.
- **Conexiones entre piezas:** resumen claro de cómo interactúa lo nuevo con el resto del proyecto.

## 3. Flujo de ramas Git

- **Crear nuevas ramas siempre desde `main`:** Cada vez que el usuario pida crear una rama nueva (por ejemplo `feature/...`, `fix/...`, etc.), la rama debe crearse **siempre partiendo de `main`** (`git checkout -b <nueva-rama> main` o cambiando primero a `main`), **salvo que el usuario indique explícitamente otra rama base**.
- Si existen cambios sin confirmar en la rama actual que impidan cambiar limpiamente a `main`, avisar al usuario antes de crear la rama.
