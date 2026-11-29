# Problemas frecuentes

## El programa no carga

- Verificar que el archivo exista y tenga extensión `.s` o `.asm`.
- Revisar los errores de ensamblado en la barra de estado o en el editor.

## Error al usar `.double`

El ensamblador acepta números flotantes, pero un `.double` debe tener un valor
numérico válido.

## La terminal parece esperar y no continúa

El programa está esperando entrada. Escribí en la Terminal o usá **Detener**
para cancelar la reanudación automática.

## No veo un panel

Usar **Ver** para volver a mostrarlo o **Ver → Restaurar vista por defecto**.

## El layout quedó raro después de actualizar

Restaurar la vista por defecto. El layout se guarda en `QSettings`.

## En Linux no abre por el plugin de plataforma

Verificar que Qt6 y los plugins de plataforma estén instalados. En un entorno
sin display, usar `QT_QPA_PLATFORM=offscreen` solo para pruebas.
