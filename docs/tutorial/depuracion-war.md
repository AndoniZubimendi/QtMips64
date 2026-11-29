# Depuración con war.s

Este tutorial muestra cómo usar la bitácora de eventos y la máquina del tiempo
para entender un atasco.

## 1. Cargar el ejemplo

Abrí `examples/war.s` y presioná **Ejecutar hasta** (`F4`).

El programa termina después de unos ciclos y deja eventos registrados.

## 2. Abrir Eventos

En el panel derecho, seleccioná la pestaña **Eventos**.

![Eventos de war.s](../images/eventos.png)

*La bitácora muestra los atascos RAW y WAR con ciclo, unidad y registro.*

## 3. Identificar el conflicto

En el ejemplo aparecen eventos como:

```text
Ciclo 4   WAR   ID    F4
Ciclo 4   RAW   ADD   F7
```

- **WAR**: una escritura espera a que se lea un registro anterior.
- **RAW**: una lectura espera un valor que todavía no fue escrito.

## 4. Ir a la instrucción

Hacé doble clic en un evento.

- Código y Editor se centran en la instrucción.
- Ciclos resalta la celda del ciclo.
- Registros resalta los registros fuente/destino.

## 5. Retroceder en el tiempo

Con el evento seleccionado, usá **Retroceder ciclo** (`Shift+F7`) una o más
veces.

![Máquina del tiempo](../images/maquina-del-tiempo.png)

*El historial, el slider y las vistas se actualizan al retroceder.*

Observá:

- los registros antes del atasco;
- las etapas del pipeline;
- la memoria;
- la lista de eventos hasta ese ciclo.

## 6. Avanzar de nuevo

Con **Avanzar ciclo** (`Shift+F8`) volvés a los estados posteriores.

También podés usar el slider de la barra de estado.

## 7. Ejecutar un paso nuevo

Si retrocedés y ejecutás **Paso a paso**, se descarta el futuro y se genera un
nuevo camino de ejecución. Los eventos posteriores se eliminan.

## Qué mirar

- ¿En qué ciclo aparece el primer `WAR`?
- ¿Qué instrucción está en ID cuando ocurre?
- ¿Qué registro está esperando?
- ¿Cómo cambia el pipeline un ciclo antes y un ciclo después?

Este flujo sirve para cualquier programa: ejecutar, abrir Eventos, saltar al
ciclo del conflicto y comparar estados.
