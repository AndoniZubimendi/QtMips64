# QtMips64

**QtMips64** es un simulador educativo de la arquitectura MIPS64 con interfaz
Qt6. Es un port portable de **WinMIPS64**, el simulador de Mike Scott y Andoni
Zubimendi.

El objetivo es que un estudiante pueda escribir un programa en ensamblador,
ensamblarlo, ejecutarlo ciclo a ciclo y observar qué ocurre en el procesador:
registros, memoria, pipeline, ciclos, atascos y terminal.

![Interfaz principal de QtMips64](images/interfaz-principal.png)

*QtMips64 con un programa cargado y las vistas de depuración.*

!!! note "Documentación en progreso"
    Esta documentación se está construyendo por etapas. Si encontrás algo
    confuso, incompleto o desactualizado, abrí un issue en el repositorio.

## Por dónde empezar

- [Tutorial: primer programa](tutorial/primer-programa.md): recorrido guiado
  desde el editor hasta la terminal.
- [Manual de usuario](manual/index.md): instalación, interfaz, ejecución y
  depuración.
- [Lenguaje ensamblador](programacion/ensamblador.md): registros, instrucciones,
  directivas, memoria y terminal.
- [Referencia](referencia/index.md): conjunto de instrucciones, directivas y
  mensajes de error.
- [Manual completo en PDF](https://AndoniZubimendi.github.io/QtMips64/QtMips64-manual.pdf): versión imprimible de esta
  documentación.

## Características principales

- Editor integrado con resaltado de sintaxis y validación en vivo.
- Paneles acoplables y perspectivas de trabajo.
- Ejecución paso a paso, multi-ciclo y continua.
- Breakpoints y seguimiento del PC.
- Bitácora de eventos y máquina del tiempo.
- Vistas vinculadas entre código, registros, ciclos, eventos y memoria.
- Terminal de texto y pantalla gráfica de 50×50.
- Pipeline con forwarding, delay slot, BTB y unidades funcionales FP.

## Requisitos

- CMake 3.21 o superior.
- Compilador con C++20.
- Qt 6.2 o superior con el módulo **Widgets**.
- Ninja o el generador nativo de la plataforma.

Para instrucciones detalladas, ver [Instalación](manual/instalacion.md).

## Proyecto

- Repositorio: <https://github.com/AndoniZubimendi/QtMips64>
- Releases: <https://github.com/AndoniZubimendi/QtMips64/releases>
- Proyecto original WinMIPS64: <http://indigo.ie/~mscott>

## Licencia

QtMips64 se distribuye bajo licencia Apache 2.0. Qt se utiliza bajo los
términos de su propia licencia.
