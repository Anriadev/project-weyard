<p align="center">
  <img src="docs/images/banner.png" alt="Project Weyard: Golden Sun 1 y 2 en una sola app de 3DS" width="100%">
</p>

<p align="center"><a href="README.md">English</a> · <b>Español</b></p>

# Project Weyard

**Project Weyard** es una app homebrew para New Nintendo 3DS que reúne en un solo lugar los dos Golden Sun de Game Boy Advance y convierte la pantalla de abajo en un panel táctil en tiempo real: mapa, grupo, Djinn, objetos, bestiario, cofres y más. También añade la [Torre de Weyard](#torre-de-weyard), un reto de 200 pisos con su propio grupo, tienda y recompensas.

Es una versión modificada del emulador [mGBA](https://mgba.io). El panel lee la memoria del juego mientras se ejecuta, así que lo que ves es lo que está pasando en tu partida. Cuando cambias algo, la app pide a las rutinas del propio juego que lo hagan, y por eso las estadísticas, clases y Psinergias siempre quedan bien.

<p align="center">
  <b>Instálalo directamente desde tu consola</b><br><br>
  <img src="docs/images/qr.png" alt="Código QR para instalar la última versión con FBI" width="230"><br>
  <sub>En FBI, elige <b>Remote Install</b> → <b>Scan QR Code</b>. Siempre instala la <a href="../../releases/latest">última versión</a>.</sub>
</p>

> [!WARNING]
> **Solo para la familia New Nintendo 3DS.** En la 2DS los juegos van demasiado lentos para jugar, y la 3DS original tiene el mismo hardware. Mira [Consolas compatibles](#consolas-compatibles) antes de instalarlo.

> [!IMPORTANT]
> **No incluye ningún juego.** Necesitas tus propias ROMs, obtenidas legalmente. Este repositorio no contiene ROMs, partidas ni estados guardados, ni enlaza a ellos. Los retratos, iconos, mapas y nombres de la pantalla de abajo se leen de tu ROM mientras juegas.

## Contenido

- [Qué hace](#qué-hace)
- [Controles](#controles)
- [Consolas compatibles](#consolas-compatibles)
- [Juegos compatibles](#juegos-compatibles)
- [Instalación](#instalación)
- [Compilar el código](#compilar-el-código)
- [Cómo está organizado](#cómo-está-organizado)
- [Estado del proyecto](#estado-del-proyecto)
- [Créditos](#créditos)
- [Licencia y aviso legal](#licencia-y-aviso-legal)

## Qué hace

En todas las imágenes, el juego está arriba y la pantalla táctil abajo. Las capturas son de la versión inglesa; con una ROM española, todo sale en español.

### Una app, dos juegos

<img src="docs/images/start.png" alt="Pantalla de inicio con los dos juegos" width="400">

Elige cualquiera de los dos desde una misma pantalla de inicio, con portada propia, animada y en 3D estereoscópico. Si tienes un juego en los dos idiomas compatibles en la tarjeta SD, puedes cambiar entre ellos aquí.

### Torre de Weyard

Un modo de juego aparte, con su propio grupo, su propia partida y un recibidor por el que caminar: 200 pisos de combates, tienda, eventos diarios y muchas cosas por reunir.

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/tower.png" alt="Recibidor de la torre con los próximos pisos en la pantalla táctil"><br><sub>El recibidor y los próximos pisos</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-battle.png" alt="Combate en un piso de la torre"><br><sub>Un combate pasado el piso 400</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-floors.png" alt="Elegir qué pisos jugar"><br><sub>Vuelve a cualquier tramo</sub></td>
  </tr>
</table>

- **Se juega desde el primer momento.** No depende de las historias: no necesitas partida en ninguno de los dos juegos, y lo que hagas en la torre no las toca.
- **200 pisos, y más después.** Hay un jefe cada cinco pisos, con el Dragón Fusión en el 100 y el Dragón Mortal en el 200. A partir de ahí, la torre sigue hasta el piso 999.
- **Enemigos de los dos juegos**, ajustados a cada piso. Algunos pisos tienen una regla especial: sin Djinn, sin Psinergia, enemigos más rápidos…
- **Los ocho personajes**, desde el nivel 5 y con equipo básico. Elige una recompensa tras cada jefe.
- **El avance se guarda cada diez pisos.** Si caes, sigues desde ahí.

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/tower-shop.png" alt="Tienda de la torre con una espada nueva elegida"><br><sub>Equipo nuevo en la tienda</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-psynergy.png" alt="Psinergias nuevas en la ficha de un personaje"><br><sub>Psinergias nuevas</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-walker.png" alt="Elegir cuál de los ocho personajes camina por el recibidor"><br><sub>Elige quién camina por la torre</sub></td>
  </tr>
</table>

Hecho para la torre, además de lo que ya traen los juegos:

- **154 objetos nuevos**: armas de todos los tipos, armaduras, escudos, cascos, brazaletes y anillos, con sus propios iconos. Con ellos llegan **24 golpes especiales nuevos**.
- **72 Psinergias nuevas**, nueve por personaje. Se aprenden subiendo de nivel, del 6 al 89.
- **24 Djinn nuevos**, para un total de 80.
- **Invocaciones por ganar**: empiezas con las cuatro básicas y los jefes guardan las otras 25.

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/tower-wheel.png" alt="Ruleta diaria con sus premios y probabilidades"><br><sub>Una tirada gratis al día</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-daily.png" alt="Página del reto diario"><br><sub>Un reto nuevo cada día</sub></td>
    <td width="33%" align="center"><img src="docs/images/tower-upgrade.png" alt="Mejorar un arma"><br><sub>Mejora tu equipo hasta +5</sub></td>
  </tr>
</table>

- **Ruleta diaria**: una tirada gratis al día. Las probabilidades están a la vista y los premios cambian cada semana.
- **Reto diario**: un combate especial al día, que paga más por cada día seguido y da un premio cada siete.
- **Eventos al azar**: tras un combate puede aparecer un Djinn salvaje, un jefe errante o una banda de ladrones. Si ya tienes el premio, recibes fragmentos.
- **Tienda y mejoras**: los combates dan fragmentos. Úsalos para comprar equipo o reforzar el que tienes.
- **Modo difícil**: enemigos más duros, el doble de fragmentos y una medalla por jefe.

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/tower-journal.png" alt="Diario de la torre"><br><sub>El diario de la torre</sub></td>
    <td width="50%" align="center"><img src="docs/images/tower-collection.png" alt="Colección con lo reunido de cada tipo"><br><sub>577 piezas por reunir</sub></td>
  </tr>
</table>

- **Diario**: bestiario, jefes con tus mejores tiempos, 24 logros y una colección que dice dónde sale cada pieza.

Necesitas la ROM de La Edad Perdida, en español o en inglés. Elige **Torre de Weyard** en la pantalla de inicio.

### Mapa

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/map.png" alt="Mapa de Daila con los tesoros marcados"><br><sub>La zona en la que estás</sub></td>
    <td width="33%" align="center"><img src="docs/images/world.png" alt="Mapa del mundo"><br><sub>El mapa del mundo</sub></td>
    <td width="33%" align="center"><img src="docs/images/chests.png" alt="Lista de tesoros que faltan"><br><sub>Lo que aún te falta</sub></td>
  </tr>
</table>

- Muestra la zona en la que estás, dibujada con los bloques del propio juego, y tu posición.
- **Ver mundo** cambia al mapa del mundo. Arrastra para moverte y usa el botón de zoom para acercarte.
- En el mapa del mundo, los nombres aparecen cuando ya has visitado el lugar.
- **Cofres** enseña los tesoros que te faltan en la zona. También salen marcados en el mapa.

### Grupo

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/party.png" alt="Resumen del grupo"><br><sub>El grupo entero</sub></td>
    <td width="33%" align="center"><img src="docs/images/character.png" alt="Ficha con estadísticas y Psinergias"><br><sub>Estadísticas, clase y Psinergias</sub></td>
    <td width="33%" align="center"><img src="docs/images/battle.png" alt="Panel de combate"><br><sub>Durante un combate</sub></td>
  </tr>
</table>

- PV, PP, nivel y estado de cada personaje de un vistazo. Toca uno para ver sus estadísticas, clase y Psinergias.
- Lanza Psinergias desde la pantalla táctil y marca tus favoritas con la estrella para tenerlas a mano en el mapa.
- Cura con objetos o Psinergias, con el mismo coste que en el menú del juego.
- Toca el nombre de la clase para ver a cuáles puede llegar y qué Djinn necesita.
- En combate, la pestaña enseña a cada enemigo con su dibujo, PV, estado y debilidades, y las invocaciones listas. Toca un enemigo para ver sus datos.

### Djinn

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/djinn.png" alt="Todos los Djinn por elemento"><br><sub>Todos los Djinn por elemento</sub></td>
    <td width="50%" align="center"><img src="docs/images/djinni.png" alt="Opciones de un Djinn"><br><sub>Cambiarlo o ponerlo en reserva</sub></td>
  </tr>
</table>

- Mira quién lleva cada Djinn y si está activo o en reserva.
- Muévelos, cámbialos, actívalos o desactívalos, viendo antes cómo cambian la clase y las estadísticas.

### Objetos

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/items.png" alt="Inventario"><br><sub>Inventario</sub></td>
    <td width="50%" align="center"><img src="docs/images/item.png" alt="Opciones de un objeto"><br><sub>Dar, quitar o comparar</sub></td>
  </tr>
</table>

- Repasa el inventario de cada personaje y lo que lleva equipado.
- Da, cambia, equipa, quita y compara objetos sin abrir el menú del juego.
- Consulta qué enemigos sueltan un objeto y con qué probabilidad.

### Guía

<table>
  <tr>
    <td width="33%" align="center"><img src="docs/images/guide.png" alt="Menú de la guía"><br><sub>Guía</sub></td>
    <td width="33%" align="center"><img src="docs/images/bestiary-list.png" alt="Lista del bestiario con el dibujo de cada enemigo"><br><sub>Bestiario</sub></td>
    <td width="33%" align="center"><img src="docs/images/bestiary.png" alt="Ficha del bestiario"><br><sub>Ficha del bestiario</sub></td>
  </tr>
</table>

- **Bestiario**: los enemigos derrotados, con su dibujo de combate, estadísticas, resistencias, botín y ataques.
- **Cofres**: lo que queda en cada lugar.
- **Djinn que faltan**: una pista corta de dónde está cada uno.
- **Invocaciones**: los Djinn que pide cada una.

### Partida y menú de pausa

<table>
  <tr>
    <td width="50%" align="center"><img src="docs/images/game.png" alt="Pestaña Partida"><br><sub>Pestaña Partida</sub></td>
    <td width="50%" align="center"><img src="docs/images/pause.png" alt="Menú de pausa"><br><sub>Menú de pausa</sub></td>
  </tr>
</table>

- Seis ranuras de guardado rápido, con imagen, y copias de seguridad automáticas de tus partidas.
- Avance rápido y tres tamaños de pantalla: original, ampliada y estirada.
- En La Edad Perdida, pasa una partida terminada de Golden Sun con la rutina del propio juego.
- El menú de pausa de mGBA con el mismo estilo: estados guardados, capturas, trucos y ajustes.
- La interfaz está en español e inglés y sigue el idioma de la ROM.

### Cartel del menú HOME

<img src="docs/images/home-banner.png" alt="Cartel 3D del menú HOME, de frente y de lado" width="640">

Cartel 3D, icono y fanfarria originales para el menú HOME.

## Controles

| Botón | Acción |
|---|---|
| Cruceta / Botón deslizante | Moverse |
| A, B, L, R, Start, Select | Igual que en Game Boy Advance |
| X | Menú de pausa |
| Y | Cambiar el tamaño de la pantalla |
| Pantalla táctil | El panel |

## Consolas compatibles

| Consola | Estado |
|---|---|
| New Nintendo 3DS XL | ✅ Probada: va fluida |
| New Nintendo 3DS, New 2DS XL | 🟡 Sin probar. Mismo hardware que la New 3DS XL, así que debería ir igual |
| Nintendo 2DS | ❌ Probada: abre, pero va demasiado lenta para jugar, y el avance rápido también va a tirones |
| Nintendo 3DS, 3DS XL | ❌ Sin probar. Mismo hardware que la 2DS, así que no se recomienda |

Los modelos antiguos tienen un procesador mucho más lento y menos memoria, y no les alcanza para emular el juego y mantener a la vez el panel táctil.

## Juegos compatibles

| Juego | Inglés (USA, Europe) | Español (Spain) |
|---|:---:|:---:|
| Golden Sun | ✅ | ✅ |
| Golden Sun: La Edad Perdida | ✅ | ✅ |

El panel depende de cómo están hechas exactamente estas versiones. Los demás idiomas aún no son compatibles.

## Instalación

Necesitas una New Nintendo 3DS, New 3DS XL o New 2DS XL ([¿por qué?](#consolas-compatibles)) con custom firmware, como [Luma3DS](https://github.com/LumaTeam/Luma3DS).

1. En [FBI](https://github.com/Steveice10/FBI), elige **Remote Install** → **Scan QR Code** y escanea el código del principio de esta página. La consola tiene que estar conectada a internet.
2. Si prefieres hacerlo a mano, descarga `ProjectWeyard.cia` desde la página de [Releases](../../releases/latest), cópialo a la tarjeta SD e instálalo con FBI.
3. Crea una carpeta llamada `mGBA` en la raíz de la SD y copia dentro tus propias ROMs (`.gba`).
4. Si ya tienes una partida, pon el archivo `.sav` junto a la ROM y con el mismo nombre exacto.
5. Abre Project Weyard desde el menú HOME y elige un juego.

Si prefieres el Homebrew Launcher, copia `ProjectWeyard.3dsx` a `/3ds/`.

Guarda una copia de tus partidas en el ordenador. La app hace las suyas, pero sigue siendo un proyecto de aficionados.

## Compilar el código

Necesitas [devkitPro](https://devkitpro.org/wiki/Getting_Started) con las herramientas de 3DS, CMake y Python 3 con [Pillow](https://python-pillow.org).

```bash
git clone https://github.com/Anriadev/project-weyard.git
cd project-weyard
./build.sh
```

En Windows, ejecútalo con la consola de devkitPro:

```powershell
C:\devkitPro\msys2\usr\bin\bash.exe -l "C:/ruta/a/project-weyard/build.sh"
```

Esto crea `dist/ProjectWeyard.3dsx`. Para obtener también el `.cia`, pon [makerom](https://github.com/3DSGuy/Project_CTR) en `tools/makerom/makerom.exe`.

Los dibujos, el modelo del cartel y la música se generan con los scripts de `tools/portada`. El resultado ya está en el repositorio: solo hay que ejecutarlos (con NumPy y SciPy) para cambiar algo.

## Cómo está organizado

| Ruta | Contenido |
|---|---|
| `mgba/` | Código de mGBA, a partir del commit [`568c431e`](https://github.com/mgba-emu/mgba/commit/568c431e0dbd32c1a1ef24230a423d6414178195), con nuestros cambios. No incluye su batería de pruebas `cinema`. |
| `mgba/src/platform/3ds/gs-*` | El panel, la pantalla de inicio, la portada y la Torre de Weyard (`gs-tower*`, `gs-gear.c`). |
| `mgba/src/gba/gs-mixer.c` | Acelera la mezcla de sonido de los juegos. |
| `mgba/perfil/` | Medidas que usa el compilador para que el emulador vaya más rápido. |
| `tools/portada/` | Generadores del icono, el cartel, la música y la portada. |
| `tools/torre/` | Pisos, equipo, iconos, Psinergias y guiones de la torre. |
| `docs/RAM_MAP.md` | Notas sobre la memoria de los dos juegos. |

## Estado del proyecto

- Hecho para una **New Nintendo 3DS XL** y probado en ella.
- Probado en la 2DS: va demasiado lento. La 3DS original comparte su hardware. Mira [Consolas compatibles](#consolas-compatibles).
- ¿Encontraste un fallo? Abre un [issue](../../issues) con el juego, su idioma, dónde estabas y qué tocaste. No adjuntes ROMs, por favor.

## Créditos

**Project Weyard** es obra de [**Anriadev**](https://github.com/Anriadev), con [Claude Code](https://claude.com/claude-code) como asistente de programación.

No existiría sin el trabajo de otras personas:

- **[mGBA](https://github.com/mgba-emu/mgba)**, de Vicki Pfau (endrift) y sus colaboradores: el emulador que lo hace funcionar todo.
- **[devkitPro](https://devkitpro.org)**, libctru y citro3d: herramientas y bibliotecas para homebrew de 3DS.
- **[makerom](https://github.com/3DSGuy/Project_CTR)**, de 3DSGuy y colaboradores: crea el `.cia`.
- **[gstla_emotracker_pack](https://github.com/Karanum/gstla_emotracker_pack)**, de Karanum: direcciones de memoria de La Edad Perdida.
- **[Alchemy](https://github.com/PascalPixel/alchemy)**, de PascalPixel: estructura de los datos de los personajes y funcionamiento de los combates y escenas.
- **StrategyWiki** y **Golden Sun Syndicate**: referencias para comprobar dónde está cada Djinn. Las pistas de la app están escritas con nuestras propias palabras.
- **[Azahar](https://github.com/azahar-emu/azahar)**: el emulador de 3DS usado en las pruebas.
- **Camelot Software Planning** y **Nintendo**: creadores de Golden Sun.

mGBA incluye otras bibliotecas de terceros; sus avisos están en [`mgba/README.md`](mgba/README.md) y en `mgba/src/third-party`.

## Licencia y aviso legal

El código se publica bajo la [Mozilla Public License 2.0](LICENSE), la misma licencia que mGBA. Los componentes de terceros conservan la suya.

Es un proyecto de fans no oficial y sin ánimo de lucro. No está afiliado, respaldado ni patrocinado por Nintendo ni por Camelot Software Planning. Golden Sun, Nintendo 3DS y Game Boy Advance son marcas de sus respectivos dueños. Las capturas de los juegos pertenecen a sus dueños, se muestran solo para explicar cómo funciona la app y no están cubiertas por la licencia de este repositorio.
