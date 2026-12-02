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

## Stores y atascos en varias etapas

Un store puede mostrar RAW en ID y en EX aunque el valor se escriba recién en
MEM. Esto es esperado: el simulador frena el store temprano para que no ocupe
EX/MEM mientras espera que el productor termine. El dato se lee del register
file en MEM. Por eso es normal ver el mismo store esperando en más de una
etapa; no significa que el resultado sea incorrecto ni que el mismo ciclo se
cuente dos veces.

## Opciones

- **Forwarding**: habilita cortocircuitos entre etapas.
- **Delay slot**: cambia el comportamiento de los saltos y detecta
  transferencias de control en el slot (`UNPREDICTABLE`).
- **BTB**: Branch Target Buffer para predicción de saltos.

## Visualización

- **Pipeline**: etapas activas del ciclo actual.
- **Ciclos**: evolución temporal por instrucción.
- **Eventos**: explicación de cada atasco.

La numeración de ciclos y los colores se comparten entre Código, Editor,
Pipeline, Ciclos y Eventos.
