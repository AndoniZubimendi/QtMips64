# Guía de estilo de código

Esta guía aplica al código nuevo y a los archivos que se modifiquen de ahora en
adelante. El código existente todavía no está formateado de forma uniforme; se
irá migrando de forma incremental, sin mezclar cambios de formato con cambios
de comportamiento.

## Formato

- C++20.
- Indentación con tabs, ancho visual 4.
- Llave de apertura en línea propia (estilo Allman), también en clases,
  funciones, `if`, `for`, `while` y `switch`.
- Límite de línea: 120 columnas.
- Punteros y referencias pegados al tipo: `Type* value`, `Type& value`.
- Una sentencia por línea.
- Sin tabs ni espacios mezclados para indentar; sin espacios al final de línea.
- Fin de línea LF y newline final.

La configuración está en `.editorconfig` y `.clang-format`.

## Llaves

Las llaves son obligatorias en todos los cuerpos de control, incluso cuando el
cuerpo es una sola sentencia:

```cpp
if (address >= codeSize)
{
	return;
}

for (const auto& item : items)
{
	process(item);
}
```

No se permite:

```cpp
if (address >= codeSize) return;
if (listo)
	hacerAlgo();
	hacerOtraCosa(); // parece parte del if, pero no lo es
```

La razón es evitar el `dangling else`, errores al agregar una segunda sentencia
y diferencias de interpretación al revisar código.

## Nombres

- Clases, structs nuevos y enums: `PascalCase`.
- Funciones y variables: `camelCase`.
- Miembros privados: `camelCase_`.
- Constantes y valores de `enum class`: `PascalCase`.
- Macros: solo si no hay alternativa; `UPPER_CASE`.

Los `struct` de datos heredados (`processor`, `pipeline`, `instruction`) se
mantienen por ahora para no mezclar un rename masivo con otros cambios.

## Tipos y C++ moderno

- Preferir `enum class` para estados y decisiones de dominio.
- Usar `nullptr`, `const`, `constexpr` y `static_cast` cuando corresponda.
- Evitar números mágicos; usar constantes con nombre.
- Preferir `std::array`, `std::span` y `std::string_view` antes que arrays
  crudos y punteros sin tamaño.
- Evitar `using namespace` en headers.
- No agregar dependencias de Qt al core.

## Formato automático

`clang-format` puede aplicarse a un archivo modificado:

```sh
clang-format -i src/core/archivo.cpp
```

La configuración tiene `InsertBraces: true`, por lo que también agrega llaves
en cuerpos de una sola sentencia.

No se deben hacer commits masivos de formato por ahora. Cuando se decida
reindentar todo el proyecto, hacerlo en un commit separado, sin cambios
funcionales, y agregarlo a `.git-blame-ignore-revs`.
