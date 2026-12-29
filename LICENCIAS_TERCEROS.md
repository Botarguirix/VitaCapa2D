# Licencias de terceros

El código propio de este repositorio es MIT ([LICENSE](LICENSE)). Lo demás conserva su licencia.

| Qué | Dónde | Licencia |
|---|---|---|
| Interfaz y algunas fórmulas de **SFML 2.5** (transformaciones, composición de texto), © 2007-2023 Laurent Gomila | `src/sf/` (reescrito y modificado) | zlib, abajo |
| **stb_truetype**, **stb_vorbis**, Sean Barrett y otros | `third_party/` | MIT o dominio público, al final de cada archivo |
| **vitaGL**, Rinnegatamante | se enlaza; `vitagl/vitagl.patch` la modifica | LGPL-3.0. El parche también es LGPL-3.0 |
| **Press Start 2P**, The Press Start 2P Project Authors | `ejemplo/datos/fuente.ttf` | SIL OFL 1.1, en `ejemplo/datos/fuente-OFL.txt` |
| Dibujos, efecto y melodía del ejemplo | `ejemplo/` | MIT, los genera `tools/haz_ejemplo.py` |

El ejecutable enlaza además bibliotecas que vienen con VitaSDK: vitaShaRK (LGPL-3.0), SceShaccCgExt (LGPL-2.1), math-neon (MIT), taiHEN (MIT),
libpng y zlib (sus propias licencias permisivas) y newlib (varias, permisivas). Con las LGPL enlazadas de forma estática, quien reciba el
programa tiene que poder volver a enlazarlo con otra versión de la biblioteca: aquí basta con este código fuente; si repartes un VPK tuyo
de código cerrado, tenlo en cuenta.

## SFML (zlib)
```
SFML - Copyright (C) 2007-2023 Laurent Gomila - laurent@sfml-dev.org

This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute
it freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this
   software in a product, an acknowledgment in the product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
```
