# Modelo de pipeline

QtMips64 hereda el modelo de pipeline de WinMIPS64. La referencia original está
en [`docs/PIPELINE.TXT`](../PIPELINE.TXT).

## Etapas

| Etapa | Función |
|---|---|
| IF | Fetch de instrucción |
| ID | Decode y lectura de registros |
| EX | Ejecución entera |
| MEM | Acceso a memoria |
| WB | Write back |

Las operaciones de punto flotante usan unidades ADD, MUL y DIV con latencias
configurables.

## Forwarding

Con forwarding habilitado, los resultados se reenvían entre etapas para evitar
algunos atascos. Sin forwarding, una instrucción que depende de otra debe
esperar a que el valor esté disponible.

## Delay slot

Si está habilitado, la instrucción siguiente a un salto se ejecuta antes de
tomar el branch. Cambia el comportamiento de los programas y de los ciclos.

Una transferencia de control dentro del delay slot de otra es UNPREDICTABLE
según la arquitectura MIPS64. QtMips64 la detecta en ID, detiene la simulación
antes de ejecutarla y emite un evento de error. Con delay slot desactivado no
se aplica: la instrucción siguiente al salto se anula. `halt` en el delay slot
sigue siendo válido y termina la ejecución.

## Branch Target Buffer

El BTB predice el destino de los branches. Un acierto evita parte del costo del
salto; un fallo genera un `BMS`.

## Errores de ejecución

Los errores fatales detienen la simulación y descartan el commit de la
instrucción que los provoca: dirección de código o datos inválida, acceso
desalineado, overflow entero, división entera por cero (`UNPREDICTABLE`) y
transferencia de control en el delay slot.

La lectura de memoria no inicializada y la división de punto flotante por cero
se registran como eventos, pero no detienen la ejecución. La primera suele
indicar un problema del programa; la segunda sigue el resultado IEEE.

## Atascos

- **RAW**: lectura después de escritura.
- **WAW**: escritura después de escritura.
- **WAR**: escritura después de lectura.
- **Estructural**: conflicto por un recurso ocupado.
- **BTS**: branch taken stall.
- **BMS**: branch misprediction stall.

Los atascos se muestran en el gráfico de Ciclos y en la bitácora de Eventos.

## Relación con las vistas

- **Ciclos** muestra la evolución temporal por instrucción.
- **Pipeline** muestra las etapas activas del ciclo seleccionado.
- **Eventos** explica qué registro o recurso causó el atasco.
- **Estadísticas** acumula ciclos, instrucciones, CPI y atascos.
