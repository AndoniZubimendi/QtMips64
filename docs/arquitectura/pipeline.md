# Pipeline

QtMips64 simula un pipeline clásico de cinco etapas:

- **IF**: Instruction Fetch.
- **ID**: Instruction Decode.
- **EX**: Execute.
- **MEM**: Memory.
- **WB**: Write Back.

Además modela unidades funcionales de punto flotante:

- ADD;
- MUL;
- DIV.

## Riesgos

El simulador detecta y muestra:

- **RAW**: lectura después de escritura.
- **WAW**: escritura después de escritura.
- **WAR**: escritura después de lectura.
- **Estructurales**: conflicto por un recurso ocupado.
- **BTS**: branch taken stall.
- **BMS**: branch misprediction stall.

## Opciones

- **Forwarding**: habilita cortocircuitos entre etapas.
- **Delay slot**: cambia el comportamiento de los saltos.
- **BTB**: Branch Target Buffer para predicción de saltos.

## Visualización

- **Pipeline**: etapas activas del ciclo actual.
- **Ciclos**: evolución temporal por instrucción.
- **Eventos**: explicación de cada atasco.

La numeración de ciclos y los colores se comparten entre Código, Editor,
Pipeline, Ciclos y Eventos.
