# VitaCapa2D

Capa para hacer o portar juegos 2D en **PS Vita** con una interfaz parecida a la de SFML 2.5, sobre vitaGL. Trae un ejemplo listo para compilar.

> **No es un juego ni un port jugable.** Salió de un port personal de Vagante, pero aquí no hay código, datos, imágenes, sonidos ni cifras de ese juego, y no sirve para jugarlo. Proyecto no oficial, sin relación con sus autores, con SFML ni con Sony. Hecho casi por completo con IA.

## Qué trae
| Parte | Archivos |
|---|---|
| Dibujo por lotes: sprites, figuras, vistas, `RenderTexture`, texturas DXT5 | `src/gfx.*`, `src/dxt.*`, `src/sf/Graphics.*` |
| Texto con cualquier `.ttf`, contorno y dibujos de los botones de la Vita | `src/sf/Text.*` |
| Efectos WAV (32 voces) y música: AAC por hardware u OGG por software | `src/audio.*`, `src/sf/Audio.*` |
| Mando, palancas, táctil delantero y trasero, y mando grabado para pruebas | `src/sf/Window.*` |
| Registro en un hilo aparte, `.ini`, lectura de archivos cambiable | `src/log.*`, `src/ini.*`, `src/archivos.*` |
| Música a AAC, grabaciones a GIF, material del ejemplo | `tools/` |
| vitaGL con arranque más rápido (recomendada) | `vitagl/` |

No es SFML completo: faltan red, hilos, shaders, `Event` y otras partes. La pantalla es siempre de 960×544.

## Compilar
Hace falta [VitaSDK](https://vitasdk.org) con vitaGL, CMake y ninja.

```bash
export VITASDK=/usr/local/vitasdk
./vitagl/compilar.sh       # recomendado: vitaGL que arranca antes
./compilar.sh              # build/ejemplo.vpk
```

La consola necesita `libshacccg.suprx` (el compilador de shaders de Sony, que no se incluye). El ejemplo escribe `registro.log` en `ux0:data/vitacapa2d/` y lee de ahí un `config.ini` opcional:

```ini
[ejemplo]
sprites = 300
captura = 0
```

## Usarla en tu proyecto
```cmake
add_subdirectory(VitaCapa2D)
target_link_libraries(mijuego vitacapa2d)
```
```cpp
gfx::init(32);                       // MiB de RAM para vitaGL
audio::init();
archivos::setBase("app0:datos/");    // o archivos::setLector(...) para leer de tu propio paquete
sf::RenderWindow ventana;
```
Mira [ejemplo/main.cpp](ejemplo/main.cpp). Llama a `sf::vitainput::poll()` una vez por fotograma.

## Estado
- Probado en una PS Vita: 60 fps con 300 sprites, con la imagen correcta, los datos leídos y la música sin cortes. Los botones y el táctil del ejemplo no se han probado a mano.
- Funciona con la vitaGL de VitaSDK y con la de `vitagl/compilar.sh`, que arranca antes. **En Vita3K solo con la segunda**: con la otra se queda en negro, sin causa conocida.
- En la Vita, con textos que cambian, se midieron tirones sueltos de unos 80 ms. Lo más probable es que sea subir cada letra nueva a la textura de la fuente: prepara antes esos textos, como hace el ejemplo.
- En Vita3K la primera captura de pantalla (`gfx::saveScreen`) puede salir negra; las siguientes, bien. Necesita `disable-surface-sync: false`.

## Licencia
Lo propio es [MIT](LICENSE). SFML, stb, vitaGL y la fuente tienen la suya: [LICENCIAS_TERCEROS.md](LICENCIAS_TERCEROS.md).

*English: a small SFML-like 2D layer for PS Vita on top of vitaGL (batched drawing, text, audio, input) with a working example. It is not SFML, not a game, and contains nothing from any game.*
