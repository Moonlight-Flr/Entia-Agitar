# Entia-Agitar

Extensión para [Entia](https://github.com/Moonlight-Flr/Entia), el editor de diagramas
entidad-relación.

Al **agitar la ventana** de Entia sale un GIF de la carpeta `gifs` mientras se agita, y se
queda unos 4 segundos al dejar de agitarla. Si hay varios, se van turnando (por orden
alfabético). Aparece y desaparece con un fundido, centrado en el lienzo y con una sombra suave.

En la pestaña **Opciones** de Entia:
- **Agitar**: activarlo o no (sin desinstalar la extensión).
- **Tamaño agitar** `[−] 50% [+]`: en % del lienzo (de 20 a 90). Nunca se sale del lienzo.

Se guardan en `agitar.cfg`, dentro de la carpeta de la extensión.

Agitar = arrastrar la ventana cambiando de sentido unas 4 veces en 1,5 segundos. Mientras se
arrastra una ventana, Windows no deja dibujar a Entia; por eso el GIF sale en una ventanita
propia (transparente, sin bordes y que no recibe clics) que sí puede animarse durante el
arrastre y sigue a la ventana de Entia. El siguiente GIF se prepara en segundo plano, para que
salga al instante y la ventana no tarde nada en moverse.

Por ahora solo funciona en Windows.

## Instalar

1. Descarga el `.zip` de la última versión en
   [Releases](https://github.com/Moonlight-Flr/Entia-Agitar/releases). Trae `extension.dll` ya
   compilada y la carpeta `gifs` vacía.
2. Con Entia cerrado, copia la carpeta `agitar` dentro de la carpeta `extensiones` (junto a
   `Entia.exe`; si no existe, Entia la crea la primera vez que se abre):

```
extensiones/
    agitar/
        extension.dll
        gifs/            ← tus GIF (.gif)
```

3. Pon tus GIF en `gifs` y abre Entia. Los botones salen en la pestaña Opciones, y la extensión
   aparece en Ayuda > Acerca de.

Para quitarla, borra la carpeta `agitar` (con Entia cerrado). No depende de ninguna otra
extensión.

## GIF

- Los que quieras. Nombres acabados en `.gif` (en minúsculas).
- Uno que ocuparía más de 100 MB en memoria no se carga (sale un aviso). Se tiene preparado
  solo el siguiente que va a salir.
- **Derechos**: esta extensión no trae GIF. Los de internet (memes, Tenor, Giphy...) suelen
  tener dueño: úsalos solo para ti y no los subas ni los repartas. Por eso `.gitignore` deja
  fuera los `.gif`.

## Compilar

Igual que Entia: [MSYS2](https://www.msys2.org/) con UCRT64 (GCC, CMake y Ninja). Desde la
terminal UCRT64, en la carpeta del proyecto:

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Queda `build/extension.dll`. `src/entia_extension.h` es una copia del de Entia (versión 1 de la
interfaz de extensiones): si Entia lo cambia, hay que copiar el nuevo.

## Licencia

Software libre bajo la [licencia MIT](LICENSE). © 2026 Moonlight

La extensión no trae ningún GIF: los que pongas son cosa tuya (y de sus autores).
