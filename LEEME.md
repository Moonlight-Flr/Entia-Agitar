# Agitar — extensión para Entia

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

Con Entia cerrado, copiar en la carpeta `extensiones` (junto a `Entia.exe`):

```
extensiones/
    agitar/
        extension.dll    (de build/, después de compilar)
        gifs/            ← tus GIF (.gif)
```

Para quitarla, borrar la carpeta `agitar` (con Entia cerrado). No depende de ninguna otra
extensión.

## GIF

- Los que quieras. Nombres acabados en `.gif` (en minúsculas).
- Uno que ocuparía más de 100 MB en memoria no se carga (sale un aviso). Se tiene preparado
  solo el siguiente que va a salir.
- **Derechos**: esta extensión no trae GIF. Los de internet (memes, Tenor, Giphy...) suelen
  tener dueño: úsalos solo para ti y no los subas ni los repartas. Por eso `.gitignore` deja
  fuera los `.gif`.

## Compilar

Proyecto aparte (CMake + MinGW, igual que Entia). Queda `build/extension.dll`.
Necesita `src/entia_extension.h` de Entia (versión 1 de la interfaz de extensiones).
