# Entia-Agitar

Extensión para [Entia](https://github.com/Moonlight-Flr/Entia), el editor de diagramas
entidad-relación.

Al **agitar la ventana** de Entia sale un GIF de la carpeta `gifs` mientras se agita, y se
queda unos 4 segundos al dejar de agitarla. Aparece y desaparece con un fundido, centrado en el
lienzo y con una sombra suave.

Agitar = arrastrar la ventana cambiando de sentido unas 4 veces en 1,5 segundos. Mientras se
arrastra una ventana, Windows no deja dibujar a Entia; por eso el GIF sale en una ventanita
propia (transparente, sin bordes y que no recibe clics) que sí puede animarse durante el
arrastre y sigue a la ventana de Entia. El siguiente GIF se prepara en segundo plano, para que
salga al instante y la ventana no tarde nada en moverse.

Por ahora solo funciona en Windows.

## Botones

En la pestaña **Extensiones** de Entia, en el grupo «Agitar»:

- **Activar**: enciende o apaga la extensión (sin desinstalarla). Apagada, el desplegable y el
  tamaño salen en gris.
- **GIF** (desplegable): qué GIF sale.
  - **En orden**: todos, uno cada vez, por orden alfabético.
  - **Al azar**: todos, uno cada vez, al azar. No se repite ninguno hasta que hayan salido
    todos.
  - **Un solo GIF**: siempre el mismo. Al elegir esta opción se abre una ventana para escoger
    el GIF de la carpeta `gifs`. Si cierras esa ventana sin escoger, no cambia nada. Para
    cambiar de GIF, vuelve a elegir «Un solo GIF». Dejando el ratón encima del desplegable se
    ve cuál está escogido.
- **Tamaño agitar** `[−] 50% [+]`: en % del lienzo (de 20 a 90); nunca se sale de él. Al pulsar
  − o + el GIF se ve al momento, para ver cómo queda, y se va 1,5 segundos después de la última
  pulsación. Si agitas la ventana mientras se está yendo, vuelve a verse del todo.

Los ajustes (lo que está activado, el modo, el tamaño y el nombre del GIF escogido) se guardan
en el archivo `agitar.cfg`, dentro de la carpeta de la extensión. Los GIF no se guardan ahí:
siempre se leen de la carpeta `gifs`.

## Instalar

Necesita Entia 0.28 o posterior (por el desplegable).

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

3. Pon tus GIF en `gifs` y abre Entia. Los botones salen en la pestaña Extensiones, y la
   extensión aparece en Ayuda > Acerca de.

Para quitarla, borra la carpeta `agitar` (con Entia cerrado). No depende de ninguna otra
extensión.

## GIF

- Los que quieras (hasta 32). Nombres acabados en `.gif` (en minúsculas).
- **Límites** de cada GIF:

  | | Recomendado | Máximo |
  |---|---|---|
  | Tamaño | hasta 500 × 500 | 1000 × 1000 |
  | Fotogramas | — | los que quepan en 150 MB (como mucho 1000) |
  | Peso del archivo | — | 100 MB |

  - Entre 501 y 1000 de ancho o de alto, se **reduce** para que quepa en 500 × 500 (sin
    deformarlo) y sale un aviso abajo, una sola vez. Ejemplo: uno de 800 × 540 sale a 500 × 338.
  - **Fotogramas**: lo que gasta memoria es el tamaño por el número de fotogramas, así que el
    máximo depende del tamaño (ya reducido): 500 × 500 → 150 fotogramas; 400 × 300 → 312;
    500 × 338 → 221; 224 × 126 o menos → 1000.
  - Si se pasa de algún máximo, no se usa, y el aviso dice de cuál: «pesa 120 MB (máx. 100)»,
    «mide 1200 × 900 (máx. 1000 × 1000)», «tiene 200 fotogramas (máx. 150 con ese tamaño)», o
    los dos que sean («mide ... y tiene ...»). Si se pasa de los tres: «no cumple ninguna
    especificación». Si no es un GIF de verdad o está roto: «no es un GIF o está dañado».
  - Uno que no vale no se vuelve a intentar (hasta que cambie el archivo), y el siguiente se
    prueba al cabo de un segundo, para que dé tiempo a leer el aviso.
  - Si **ninguno** vale (o la carpeta está vacía), sale en su lugar un recuadro con el título
    «No hay GIF útiles» y una barra de carga animada.
  - **Cuántos fotogramas tiene un GIF**: si se pasa, lo dice el propio aviso. Si no, en
    [ezgif.com/split](https://ezgif.com/split) (lo separa en fotogramas y los cuenta) o
    abriéndolo con [GIMP](https://www.gimp.org/) (cada fotograma es una capa).
- Se tiene preparado solo el siguiente que va a salir (en segundo plano, en un hilo aparte, sin
  parar Entia): solo hay uno en memoria cada vez (como mucho unos 150 MB), así que tener muchos
  en la carpeta no gasta más.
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

Queda `build/extension.dll`. `src/entia_extension.h` es una copia del de Entia (versión 2 de la
interfaz de extensiones): si Entia lo cambia, hay que copiar el nuevo.

## Licencia

Software libre bajo la [licencia MIT](LICENSE). © 2026 Moonlight

La extensión no trae ningún GIF: los que pongas son cosa tuya (y de sus autores).
