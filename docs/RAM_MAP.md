# Mapa de RAM de Golden Sun (GBA) para el panel 3DS

Estado de cada dato:
- **FUENTE**: sacado de código abierto que lo usa en la práctica. Pendiente de comprobar con nuestra ROM.
- **HIPÓTESIS**: deducido; hay que verificarlo antes de usarlo.
- **VERIFICADO**: comprobado con un volcado de RAM real del juego.

Toda la RAM listada es EWRAM (`0x02000000`–`0x0203FFFF`).

## Golden Sun: La Edad Perdida (TLA / GS2)

Fuente principal: [Karanum/gstla_emotracker_pack](https://github.com/Karanum/gstla_emotracker_pack),
`scripts/autotracking.lua` y `scripts/autotracking_data.lua`.

### Detección de "en partida"
| Dirección | Tipo | Significado | Estado |
|---|---|---|---|
| `0x02000428` | u16 | `> 1` = en partida (no en título) | FUENTE |

### Flags globales (array de bits)
- Flag `n` → byte `0x02000040 + (n >> 3)`, bit `n & 7`. FUENTE
- Flags `0x0`–`0x7`: personaje unido al grupo (Isaac, Garet, Ivan, Mia, Felix, Jenna, Sheba, Piers). FUENTE
- `0x02000042` u16: tablillas (flags `0x10`–`0x1F`). FUENTE
- Cofres: flags `0x800`–`0xFFF` (`0x02000140`–`0x0200023F`). FUENTE

### Djinn obtenidos
- `0x02000046`: 5 × u16 = 80 bits, **20 bits por elemento** (TLA usa 18; sobran 2).
  - bits 0–19 Venus, 20–39 Mercurio, 40–59 Marte, 60–79 Júpiter. FUENTE
  - Bit a 1 = djinn conseguido. Es el recuento global; **no** dice a quién está asignado ni si está en reposo.
- Asignación por personaje y estado (Set/Standby/Recovery): está en el bloque de personaje. **Offset desconocido.** HIPÓTESIS pendiente.

### Invocaciones
- `0x0200024E` u16: bits 0–12 = Zagan, Megaera, Flora, Moloch, Ulysses, Haures, Eclipse, Coatlicue, Daedalus, Azul, Catastrophe, Charon, Iris. FUENTE

### Bloque de personaje
- Índices: 0 Isaac, 1 Garet, 2 Ivan, 3 Mia, 4 Felix, 5 Jenna, 6 Sheba, 7 Piers.
- **Tamaño (stride): `0x14C`.** FUENTE
- **Base: `0x02000520 + pc * 0x14C`.** VERIFICADO el 2026-12-21: en una partida nueva el panel muestra
  a Felix y Jenna, nivel 5. La hipótesis anterior (`0x02000500`) era incorrecta en este juego.

| Offset en el bloque | Contenido | Estado |
|---|---|---|
| `+0x58` (`0x02000578` para Isaac) | Psynergy: 32 × u32; id = u16 bajo, válido si `id > 0 && (id & 0xF000) == 0` | FUENTE |
| `+0xD8` (`0x020005F8` para Isaac) | Objetos: 15 × u16; id del objeto = `& 0x1FF` | FUENTE |
| bits altos del u16 de objeto | 9 equipado, 10 roto, 11-15 cantidad menos uno | equipado y cantidad VERIFICADO en GS1; roto FUENTE |
| `+0x00` | nombre (texto) | HIPÓTESIS |
| nivel, PV/PP actuales y máx., ATQ/DEF/AGI/SUERTE, EXP, clase | ? | Por localizar |

### Objetos clave usados (artefactos)
- `0x0200208B + artifact_id` (byte). Por ejemplo, Cura Hongo (Healing Fungus) → `0x02002186`. FUENTE

### Pendiente en TLA
Monedas, número y orden del grupo, ID de mapa/sala, posición X/Y del jugador, tiempo de juego.

## Golden Sun (GS1)

Comprobado el 2026-12-21 con un savestate real (`.ss1`, inicio de partida) y el menú del juego:
Isaac, nivel 1, PV 30/30, PP 13/13.

- **Base `0x02000500`, stride `0x14C`.** VERIFICADO: aparecen los nombres de los 8 bloques en su sitio.
- Personajes unidos en `0x02000040`: solo Isaac. Coincide con la partida.

| Offset | Contenido | Estado |
|---|---|---|
| `+0x00` | nombre (texto terminado en 0) | VERIFICADO |
| `+0x0F` | nivel (u8) | VERIFICADO |
| `+0x34`, `+0x36` | PV máximo, PP máximo (s16) | FUENTE (Alchemy); valor VERIFICADO |
| `+0x38`, `+0x3A` | PV actual, PP actual (s16) | FUENTE (Alchemy); valor VERIFICADO |
| `+0x3C`, `+0x3E`, `+0x40` | ataque, defensa, agilidad (u16) | FUENTE |
| `+0x42` | suerte (u8) | FUENTE |
| `+0x58` | Psynergy (32 × u32) | FUENTE |
| `+0xD8` | objetos (15 × u16) | VERIFICADO contra el menú del juego |
| `+0xF8`, `+0x108` | Djinn que tiene / activos (4 × u32, un bit por Djinn) | FUENTE |
| `+0x118`, `+0x11C` | número de Djinn que tiene / activos (4 × u8) | FUENTE |
| `+0x124` | experiencia (u32) | FUENTE; valor 0 coincide |
| `+0x129` | clase (u8); nombre en el mensaje 1857 + n (GS1), 2915 + n (GS2) | VERIFICADO contra el menú |

Los mismos offsets de personaje valen para los dos juegos (fuente:
[Alchemy](https://github.com/PascalPixel/alchemy)). Orden de elementos: Venus, Mercurio, Marte, Júpiter.

Los bits de Djinn siguen el orden de cada elemento (GS1: 0-6, GS2: 0-17). Los bits 18 y 19 son
reservas del juego y el panel no los cuenta.

**Escena actual** (s16), para saber si hay partida: GS1 `0x02000408`, GS2 `0x02000428`. Vale 0 en el título
y más de 1 jugando. Comprobado: 3 en la partida real de GS1; 0 al poner el nombre en GS2.

### Estado general de GS1 (empieza en `0x02000240`)

| Dirección | Contenido | Estado |
|---|---|---|
| `0x02000250` | monedas (u32), también en GS2 | FUENTE; 0 en la partida de GS1 y 200 al empezar GS2 |
| `0x0200040C` | área (s16) | FUENTE |
| `0x0200041A` | mapa (s16) | FUENTE |
| `0x0200041C`, `0x02000420` | posición x, y (16.16) | FUENTE |
| `0x02000438` | orden del grupo (8 × u8) | FUENTE |

En GS2 este bloque es más grande y sus posiciones están por comprobar.

## Nombres de objetos (en la ROM)

`gs-text.c` los descomprime de la ROM de quien juega. El nombre del objeto `n` es el mensaje `386 + n` en GS1
y `607 + n` en GS2 (versiones en inglés, `AGSE` y `AGFE`). En otros idiomas no está comprobado y el panel
muestra "Objeto n". Comprobado: 270 y 461 nombres iguales con dos lectores independientes.

## Mapa

Todo comprobado el 2026-12-21 con estados guardados de los dos juegos. Código: `gs-mapdata.c` (lectura) y
`gs-map.c` (pestaña).

**Bloque de estado** (GS1 `0x02000400`, GS2 `0x02000420`): +0 escena siguiente, +2 entrada, +8/+A escena y entrada
de regreso, +0xC área, +0x1A mapa (1 = mundo), +0x1C x, +0x20 altura, +0x24 y (16.16). En zonas normales esa
posición no se actualiza siempre. La "escena actual" de arriba (`0x408`/`0x428`) es en realidad la de regreso.

**Datos de la zona**: puntero en IWRAM `0x03001E70` (GS1) o `0x03000020` (GS2).

| Desde | Contenido |
|---|---|
| `+0` | puntero a la posición de la cámara (x, altura, y); la cámara se detiene en los bordes |
| cámara `+0x60` | puntero al personaje al que sigue; su posición (x, altura, y) está en `+8` |
| `+236` | límites: x mín., y mín., x máx., y máx. (16.16) |
| `+256` GS1, `+260` GS2 | capas activas (3 × u8) |
| `+260` paso 48 GS1, `+264` paso 56 GS2 | capas; puntero a su rejilla en `+44` / `+48` |

En pantalla un personaje se ve en `y - altura`. Rejilla en `0x02010000` (128 × 128, 4 bytes, 12 bits bajos = bloque)
y bloques en `0x02020000` (4 tiles). La capa k usa el fondo 3 - k; una capa puede ser luz translúcida (BLDCNT).

**Indicadores** (u8 en `0x02000060`, los dos juegos): bit 3 combate, bit 4 diálogo o escena, bit 6 menú abierto.
En combates y menús parte de los gráficos de la zona se sobrescribe, y el mapa no se vuelve a pintar.

**Dibujo del mundo** (ROM): GS1 tabla `0x320000` recurso 27 (240 × 160); GS2 tabla `0x680000` recurso 36 (512 × 384).
**Nombres de lugar**: mensaje 2459 + n (GS1) y 3672 + n (GS2), solo en inglés.

## Cómo verificaremos

1. Jugar con nuestro mGBA y crear un estado guardado (savestate) en un punto conocido
   (por ejemplo: Isaac nivel 5, 120 monedas, 3 Djinn Venus).
2. Extraer la EWRAM del savestate con un script de Python (`tools/`).
3. Buscar los valores conocidos (nombre "Isaac", nivel, monedas…) y fijar cada offset.
4. Cambiar un valor en el juego, hacer otro savestate y comparar los dos volcados (diff) para localizar
   lo que falte (posición, mapa).

## Retratos de los personajes (en la ROM)

Verificado en los dos juegos (USA, Europe). Lector: `gs-faces.c`.

- Tabla de recursos (punteros de 32 bits): GS1 `0x320000`, recurso 240 (ROM `0x4366F8`); GS2 `0x680000`, recurso 470 (ROM `0x95BB58`).
- El recurso empieza con un desplazamiento `u16` por icono. Los iconos 0 a 7 son Isaac, Garet, Ivan, Mia, Felix, Jenna, Sheba y Piers.
- Cada icono: paleta de 16 colores BGR555 (32 bytes) y 32 x 32 pixeles comprimidos, por filas.
- Compresion: bits desde el menos significativo y lista de colores recientes (empieza 0..15; el color usado pasa al frente).
  Cada color va precedido de un bit: 0 = el primero de la lista; 1 = sigue un codigo de puesto. Tras escribirlo, un bit 0 lo repite una vez mas.
  Puestos: `00`=1, `010`/`011`=2/3, `100`/`101`=4/5, `110`... con mas unos para los siguientes; `11111111`+`0`=15, +`1`=fin. Detalle en `_place()`.

## Aspecto del panel

Imita los menús de los juegos. Los dibujos de los juegos se leen de la ROM al abrirla (`gs-skin.c`); el programa no lleva ninguno. Ventanas, botones, bolas de elemento, flechas y chinchetas se dibujan en `gs-ui.c`, que guarda todo en una sola textura de 512 × 512 (RGBA5551). Con una ROM desconocida se usa la letra de la consola y no hay iconos. El aspecto anterior está en `copias/aspecto-anterior.zip`.

El panel solo se repinta cuando cambia algo (`_unchanged` en `gs-panel.c`, `panelKept` en `main.c`) y una vez por segundo; el mapa, siempre.

Posiciones en la ROM (versiones en inglés, GS1 / GS2):

| Qué | GS1 | GS2 | Formato |
|---|---|---|---|
| Letra de los menús | `0x3213B0` | `0x682410` | cuadros 8 × 8 de 4 bits desde el espacio; 1 = letra, 3 = sombra, 4 = fondo. Solo ASCII: tildes, ñ, ¿ y ¡ se componen |
| Letra de los diálogos | `0x32224` | `0x5A4E0` | 32 bytes por letra desde el espacio: u16 ancho y 15 filas u16; Latin-1 |
| Iconos de objetos | `0x29EE4` (255) | `0x4EB58` (370) | punteros; 16 × 16, misma compresión que los retratos, sin paleta |
| Iconos de Psinergias | `0x2DE88` (160) | `0x54A14` (260) | igual |
| Iconos de menú | recurso 241 | recurso 471 | tabla u16; LZ de 1024 bytes, 4 × 4 cuadros; se usan 24 × 24 |
| Paleta de los iconos | `0x779C` | `0x17B10` | 224 colores; el 0, transparente |
| Portada 240 × 160 | recurso 22 | recurso 22 | paleta (256 / 224 colores) y cuadros de 8 bits; GS1 LZ sin indicador, GS2 con él |
| Descripción de objeto | mensaje 117 + id | 146 + id | |
| Descripción de Psinergia | mensaje 1338 + id | 2181 + id | Djinn: id = 300 + 20 × elemento + número |

Número de icono: objeto, u16 en +6 de su ficha; Psinergia, u16 en +4.

La pantalla inicial lee de cada ROM solo los trozos que necesita (`gsSkinChunk`), sobre `romBuffer`, que está libre mientras no hay juego abierto.

### Tamaño de la imagen

La app abre en «Ampliada» (`SM_AF_TOP`, 360 × 240). El botón Pantalla de la pestaña Partida pasa por original, ampliada y estirada (`gsShortcutsScreen`) y lo guarda en `config.ini` (`screenMode`), igual que Ajustes. Si ya había un `screenMode` guardado, manda ese.

### Menús de mGBA

`gs-menu.c` da a los menús de mGBA (pausa, estados, ajustes, botones, trucos, archivos y avisos) el mismo aspecto, a través de `GUIMenuSetSkin` (`mgba-util/gui/menu.h`, `util/gui/menu.c`). Los textos se traducen al dibujar con la tabla `words`; no hay que traducirlos en su sitio, porque algunos son también claves de `config.ini`. Con el aspecto nuevo basta un toque para elegir, y reiniciar o cargar un estado piden confirmación. Las opciones de Game Boy solo salen con un juego de Game Boy.

## Atajos y Psinergia de campo

Código: `gs-shortcuts.c`. Comprobado el 2026-12-22 en los dos juegos (versiones en inglés).
En pantalla está repartido: las Psinergias, en la ficha de cada personaje (pestaña Grupo; primero las que se pueden lanzar,
con una gema); guardar, cargar y avance rápido, en la pestaña Partida.

**Desde el bloque de estado** (GS1 `0x02000400`, GS2 `0x02000420`): `+0x58` y `+0x5A` teclas de los dos atajos (L y R),
`+0x60` y `+0x62` su asignación (u16: bits 15-14 tipo, 0 Psinergia y 1 objeto; 13-10 personaje; 9-0 número).
**Personaje** `+0x58`: 32 × u32 con las Psinergias que sabe (número en los 14 bits bajos).

| | GS1 | GS2 |
|---|---|---|
| Tabla de Psinergia en la ROM | `0x7EE58`, 16 bytes | `0xB7C14`, 12 bytes |
| Elemento / coste en PP | `+2` / `+9` | `+2` / `+9` |
| Tipo de campo (0 = no sirve fuera de combate) | `+12` | `+6` |
| Mensaje con el nombre | 819 + n | 1447 + n |

Para lanzar, el panel escribe el atajo L, pulsa L unos fotogramas y devuelve el atajo que hubiera. No sirve en el mapa del mundo: allí el juego usa L y R para el mapa y el zoom.
El guardado rápido va en la ranura 10 (`.ss10`), aparte de las del menú de mGBA. El avance rápido emula un fotograma
de más sin dibujarlo; en Azahar casi no gana velocidad, porque el límite es la CPU.

## Mover Djinn

Código: `gs-djinn.c` (las llamadas al juego, en `gs-call.c`), pantallas en `gs-panel.c` (`_drawDjinn`, `_drawTrade`). El panel no escribe los datos: llama a las
rutinas del propio juego entre dos fotogramas, y ellas recalculan clase y estadísticas. Solo cuando el juego espera al
siguiente fotograma y no hay combate, diálogo ni menú (`0x02000060 & 0x58`); si no llega el momento en 45 fotogramas, avisa.
Al cargar la ROM se comprueban las tablas de llamadas; si no coinciden, los Djinn solo se pueden ver.

| Rutina | GS1 | GS2 |
|---|---|---|
| Activar | `0x0807A2E4` | `0x080B0C9C` |
| Poner en espera | `0x0807A350` | `0x080B0D04` |
| Quitar de la lista de espera | `0x0807A3A8` | `0x080B0D58` |
| Añadir a la lista de espera | `0x0807A458` | `0x080B0E04` |
| Pasar a otro personaje | `0x0807A498` | `0x080B0E40` |
| Recalcular personaje | `0x08077428` | `0x080AD3F8` |
| Quitar atajos que ya nadie sabe | `0x08091858` | `0x080D2454` |

**Lista de espera** en `0x02000254`: 4 bytes por Djinn (elemento, número, personaje, turnos con signo: -1 en espera,
-2 usado en una invocación, > 0 recuperándose). Cabe un máximo de 64 en GS1 y 72 en GS2, y detrás va la cuenta (u32):
`0x02000354` en GS1, `0x02000374` en GS2.

**Reglas del menú**, que el panel respeta: solo se puede dar un Djinn sin recibir otro si el reparto queda igualado
(GS1: nadie del grupo a más de uno de otro; GS2: solo cuentan los dos implicados); si no, hay que cambiarlo.
Los que se recuperan no se mueven. Máximo 10 de un elemento por personaje.

Comprobado el 2026-12-22 en PC: activar, poner en espera, dar y cambiar dejan personajes, lista, atajos e indicadores
idénticos byte a byte a hacerlo en el menú del juego, en los dos juegos.

## Mover y equipar objetos

Código: `gs-items.c`, pantallas en `gs-panel.c` (`_drawItem`, `_drawSwap`). Igual que con los Djinn: rutinas del juego, entre
dos fotogramas y en el mismo orden que su menú. GS1 recalcula y luego refresca Psinergias; GS2, al revés.

| | GS1 | GS2 |
|---|---|---|
| Añadir objeto (personaje, objeto) | `0x08078588` | `0x080AED6C` |
| Quitar uno (personaje, hueco) | `0x080788C4` | `0x080AF148` |
| Equipar (personaje, hueco) | `0x08078708` | `0x080AEF34` |
| Refrescar Psinergias | `0x08078BF0` | `0x080B02D4` |
| Fichas de objetos en la ROM, 0x2C bytes | `0x7B6A8` | `0xB2364` |

**Hueco** (u16, 15 por personaje): bits 0-8 número, 9 equipado, 10 roto, 11-15 cantidad menos uno.
**Ficha**: `+2` tipo, `+3` marcas (1 maldito, 2 no se puede quitar, 8 importante, 16 se apila), `+4` quién lo equipa (un bit por personaje).

**Reglas del menú**: se da si hay hueco, o si ya lleva de ese y no llega a 30; sin hueco hay que cambiarlo por otro (pilas
enteras). Lo equipado que no se puede quitar tampoco se da ni se cambia. Al pasarlo llega sin equipar.
Desequipar no tiene rutina: el menú borra el bit 9 y recalcula, y el panel hace lo mismo.

Comprobado el 2026-12-22 en PC, en los dos juegos: dar, cambiar, equipar y quitar dejan personajes, atajos e indicadores
idénticos byte a byte a hacerlo en el menú; los casos no permitidos no cambian nada.

## Comparar, curar, invocaciones y traspaso

**Vistas previas** (`gsItemsCompare`, `gsDjinnPreview`): hacen el cambio de verdad con las rutinas del juego entre dos
fotogramas, leen el resultado (`gs-stats.c`) y devuelven los personajes y la tabla de recuperación a como estaban. Una por
fotograma. En el prólogo de GS1 (marca `0x20`) el juego fuerza la clase infantil, sin nombre: el panel no la enseña.

**Curar** (`gs-heal.c`): objetos 180-190 y 233, Psinergias 90-99 y 101 (GS1) y 87-99 y 101 (GS2). Sin efecto, no se gasta nada.
Estados del personaje: `+304` maldito, `+305` veneno (1) o veneno mortal (2).

**Invocaciones** (`gs-summons.c`): orden en `0x84A8C` / `0xC14EC`, costes en `0x84A9C` (16) / `0xC150C` (29), 8 bytes cada una.
Aprendidas: bits en EWRAM `0x24C`; las 16 primeras se dan por sabidas. En espera: entrada de recuperación con turnos -1.

**Pistas de Djinn** (`gs-hints.c`): textos propios a partir de StrategyWiki y Golden Sun Syndicate, que coinciden.

**Pasar la partida** (`gs-transfer.c`): lee el `.sav` de GS1 (partes 0-2, "CAMELOT" y suma de bytes), elige la partida
terminada (byte 49) con más tiempo (la imagen de la memoria empieza tras la cabecera de 16 bytes del sector) y llama a `gmDataTransferApply` (`0x080AE411`) con los datos en el relleno libre
del final de la ROM, que luego se restaura. Se conservan monedas, tiempo, opciones y grupo de Felix. Los de Isaac
llegan cuando se unen en la historia. No se ofrece si ya están (marca `0x22`); marca `0x2F`: ya pasada.

Comprobado el 2026-12-22 en PC (vista previa igual al cambio real en los casos probados, curas, traspaso y unión
de Isaac con una partida terminada **real**, nivel 54 y 28 Djinn) y en Azahar. Falta en la consola.
Los `.sps` (SharkPort) llevan el `.sav` de 64 KB dentro: cuatro campos con su longitud, 28 bytes y los datos.

## Versiones españolas (AGSS y AGFS)

Mismo código, datos, dibujos y RAM que las inglesas, en otro sitio de la ROM. Todo pasa por `gs-region.c`; letra e iconos, por
la tabla de `gs-skin.c`.

| Qué | GS1 | GS2 |
|---|---|---|
| Tablas de saltos | +0x5000 | +0x9000 |
| Objetos, Psinergias, invocaciones | +0x5000 | +0x900C |
| Tabla de recursos | `0x321800` | `0x680000` (igual) |
| Textos: objetos, sus descripciones, Psinergias, las suyas, clases, lugares | 364, 95, 1066, 1585, 2104, 3039 | 607, 146, 1908, 2642, 3376, 4133 |

Letras con tilde: un byte, como Latin-1. Los `.sav` ingleses se abren en las españolas (comprobado en los dos juegos); los estados
guardados (`.ss`) no se deben mezclar, porque guardan direcciones de la ROM.
En `overrides.c` se añadió `AGFS` con su bucle de espera (`0x8013566`): sin él el juego nunca descansa y el panel no puede llamar a sus rutinas.

## Velocidad

Entre el 47 y el 60 % de las instrucciones que ejecutan los dos juegos son sus propios bucles de mezcla de sonido.
Cambios en el emulador (todos dan el mismo resultado que el original, ciclo a ciclo):

- `src/gba/gs-mixer.c`: hace en nativo los bucles de mezcla y una raíz cuadrada. Los reconoce por la huella de sus
  instrucciones; si no coincide, se interpretan como siempre. Se engancha en `_ARMInstructionB` y `ARMRunLoop`.
- `isa-inlines.h`, `isa-thumb.c`, `isa-arm.c`: banderas de sumas y restas con las del propio procesador.
- `src/gba/memory.c`: camino corto para IWRAM, EWRAM y ROM. `src/gba/audio.c`: no recalcula canales PSG parados.
- `src/gba/core.c`: `threadedVideo.flushScanline` no se aplicaba al abrir un juego y el hilo de dibujo perdía media imagen.
- `proxy.c`, `thread-proxy.c`: el dibujo puede ir hasta un fotograma por detrás. `main.c` enseña solo imágenes
  completas (tres búferes); si va bien de tiempo, espera a la del fotograma actual para no añadir retraso.

Milisegundos por fotograma en Azahar (el límite para 60 FPS es 16,7), antes y después:

| Escena | Antes | Después |
|---|---|---|
| GS1 casa | 14 a 17 | 8 |
| GS1 combate | 20,6 | 10,5 |
| GS1 mapa del mundo | sin medida (29,3 a mitad del trabajo) | 22 |
| GS2 pueblo | 31,2 | 21,3 |
| GS2 mapa del mundo | sin medida (32,4 a mitad del trabajo) | 20 |

Para medir: compilar con `-DGS_PRUEBA=ON`, poner `1` o `2` en `/mGBA/prueba.txt` y leer `/mGBA/medida.txt`
(también deja huellas de RAM e imagen). Está apagado en la versión normal. Falta medir en la consola.

### Audio sin cortes y menos interrupciones (26-12-2026)

- Causa de los cortes: la cola de sonido empezaba con un solo bloque de ~20 ms y nunca recuperaba colchon, asi que se vaciaba
  cada pocos segundos aunque el juego fuera a tiempo. `main.c`: reserva de 80 ms, correccion de ritmo de hasta 0,8 % y
  fotogramas por turno (un retraso corto se recupera). Tambien habia un `memset` que se salia de `audioLeft`.
- `timer.c`, `audio.c`: GS2 pide sonido 1056 veces por fotograma (GS1, 352). Los avisos que solo avanzan la muestra se aplican
  juntos (`GBATimerCatchUp`); `GBATimerSync` antes de tocar relojes, control de sonido o guardar estado. RAM, registros, ciclos
  e imagen salen identicos; la muestra se coloca a su hora exacta (puede moverse una muestra respecto a antes).
- `mgba/perfil/*.gcda`: perfil de los dos juegos y la torre para GCC (`GS_PERFIL_USAR`). Si cambia mucho un archivo o el
  compilador, hay que rehacerlo: compilar con `-fprofile-generate`, jugar y copiar los `.gcda`. Sin ellos compila igual.
- Azahar mide a 268 MHz; la New 3DS va a 804. A 268: GS1 9,7 -> 7,3 ms, GS2 20,5 -> 18,5, torre 22,1 -> 20.
- Para contar silencios en Azahar: un `sdmc:/3ds/dspfirm.cdc` de relleno, `cpu_clock_percentage=300` y `1r`/`2r`/`3r` en
  `prueba.txt` (con `k` detras juega solo). Antes: 1 corte cada 4 a 6 s en los tres; despues: 0 en un minuto en cada uno.

## Idioma del port

El port usa el idioma de la ROM (cuarta letra del código, `0xAF`): `S`, español; cualquier otra, inglés.
- `gs-lang.c`: tabla español → inglés, **ordenada por bytes** (se busca con `bsearch`; un texto nuevo va en su sitio).
  En el código los textos se escriben en español; `gsUiText`, `gsUiTitle`, `gsUiButton` y `gsUiNote` los traducen al dibujar.
  Las frases montadas con `snprintf` necesitan `gsT()` en el formato y en cada trozo.
- `gsPanelLoadGame` fija el idioma y trata el mismo juego en otro idioma como otro juego (vacía los nombres guardados).
- `gs-selector.c` usa el idioma de la ROM señalada. `gs-menu.c`: con ROM inglesa deja los textos originales de mGBA.

## Copias de seguridad

`gs-backups.c`: al abrir un juego (no al volver de la pausa) copia su `.sav` a `/mGBA/copias/<ROM> <fecha hora>.sav` si no hay
ya una igual; guarda las 5 últimas por ROM. Lee el archivo real (`savedata.realVf`), porque al abrir un estado mGBA tapa la
partida de la tarjeta con la que lleva dentro y, al guardar en el juego, la reemplaza; «Reiniciar» no la destapa.
Si no coinciden se avisa en Partida. Recuperar: copia antes la de la tarjeta y la que usa el juego, destapa, escribe,
comprueba y reinicia. Resumen de cada partida, tras la cabecera del sector: nombre `+0`, nivel `+12`, fotogramas `+16`, monedas `+20`, Djinn `+24`.

## Combate

Enemigos: seis huecos con la misma ficha que los personajes (`0x14C`), en EWRAM `0x30878` (GS1) y `0x308C8` (GS2), igual en
las versiones inglesas y españolas. Hueco vacío: nombre y PV máximos a 0. El nombre ya viene en el idioma de la ROM.
Elementos (personajes y enemigos): en `+0x48`, poder y resistencia (u16) de Venus, Mercurio, Marte y Júpiter; el panel llama
«débil» al elemento de menor resistencia (ninguno si son todas iguales).
Combate = bit 3 de `0x02000060` y algún enemigo válido. Al empezar, el panel pasa a la pestaña Grupo («Combate») y al acabar
vuelve a la que había, si no se cambió. Djinn recuperándose = los que se tienen, menos activos, menos en espera (tabla `0x254`).

## Clases (gs-classes.c)

Direcciones de la ROM inglesa (GS1 / GS2); en la española, más `0x5000` / `0x900C`.
- Clases: `0x84B1C` (203) / `0xC15F4` (244), de `0x54` bytes: +0 familia (u32), +4 nivel que pide de cada elemento (4×u8),
  +8 multiplicadores en décimas (PV, PP, ATQ, DEF, AGI, SUERTE), +16 dieciséis Psinergias con su nivel
  (GS1: u8 número, u8 nivel, 2 vacíos; GS2: u16 número, u16 nivel).
- Familia por elemento más fuerte y segundo: `0x88DB8` / `0xC6604`, u32 [4][4].
- Fuerza propia de cada personaje: `0x844EC` / `0xC0F4C` + id × `0xB4` + `0x92` (4×u8; 54 en el suyo).
- Regla (rutinas `0x080799B0` / `0x080B0144`): fuerza = 10 × Djinn activos + la propia. Los dos elementos mayores dan la
  familia (si el segundo no llega a 10, cuenta el primero dos veces); vale la última clase de la familia con todos sus niveles × 10
  alcanzados. GS2: Nadia 2→13, Piers 6→14, y los objetos 443, 444 y 445 equipados dan las familias 15, 16 y 17.
  GS1: en el prólogo, clases 200 y 201; Nadia, 202.
- Comprobado contra la rutina del juego en los 48.400 repartos posibles de las cuatro ROMs.
- Psinergias: hay 519 en GS1 y 734 en GS2 (las de los objetos de clase pasan de 512).

## Psinergias favoritas

Hasta seis por juego, en `config.ini`: `gsFavorites1` y `gsFavorites2`, por parejas personaje.Psinergia (`0.90 4.140`); valen para
las dos lenguas y para todas las partidas de ese juego. Se marcan con la estrella de la ficha y salen debajo del mapa
(`gsFavoritesDraw`; el mapa se encoge con `bottom`). Se ocultan si el personaje no está o ya no la sabe; al marcar otra con las seis
ocupadas, una oculta deja su sitio.

## Ranuras de guardado (gs-slots.c)

Seis por ROM: estados normales de mGBA, `.ss10` a `.ss15` (la antigua ranura rápida era `.ss10`, y sigue valiendo). Detrás de los datos
de mGBA, que él ya no lee, va la imagen (60 × 40, RGB565: la media de cada cuadro de 4 × 4) y la ficha `struct Info` (marca `GS3DSr1`,
hora, número del lugar, nivel y nombre). Sin esa marca sale «Sin imagen» con la fecha de mGBA, si la tiene.

## Cofres por lugar (gs-chests.c, gs-chestdata.c)

La marca del juego está en el array de flags (`0x02000040 + (n >> 3)`). La tabla se generó fuera (guiones en `docs/herramientas`, pensados
para la carpeta temporal donde se hicieron); inglesa y española dan lo mismo.

- **GS1**: en las listas de sucesos de cada mapa (recursos 879-974, comprimidos, se cargan en `0x02008000`). Registros de 12 bytes:
  `u32 tipo, u16 número, u16 marca, u32 valor`, fin `0xFFFFFFFF`. Tesoro: `tipo & 15 == 3` y número desde `0x64`; `tipo >> 4 & 15` es el
  recipiente (1 cofre). Valor `>> 20`: 1 objeto, 2 monedas, 5 mímico; el 3 (dos casos) no se cuenta, no se sabe qué es.
  La lista de cada escena la da la rutina 4 del mapa (`0x02008021`), que mira la escena y a veces una marca.
- **GS2**: tabla en ROM `0xF2204` (+`0x8FF4` en la española): `u16 0x4000 | escena, u16 0xFFFF` y registros `u16 tipo, número, marca,
  contenido` (bit 15: monedas). Tipo `0x80` cofre, `0x81` mímico, `0x84` tablilla (marcas `0x10`-`0x1C`), `0x82` cofre vacío que no cuenta.
  Tampoco los de contenido 0. El último grupo es el mapa del mundo (`0x4002`), cinco registros.
- **Escenas**: tabla de 8 bytes en `0x9F1A8` (GS1, 201) y `0xF17A8` (GS2, 325): `u16 recurso, u8 zona, ...`. De la zona sale el nombre.
- Comprobado con una partida terminada de GS1 (181 de 196) y otra muy avanzada de GS2. Cogido uno en directo en cada
  juego (casa de Val y casa de Daila): cuenta y marca cambian al momento.

### Marcas en el mapa (gsMapTreasures y gsMapFindEvents en gs-mapdata.c)

- **GS1**: la lista de sucesos activa está en `[IWRAM 0x1EBC] + 0x10` (puntero). Depende de la historia: en la escena 7 hay cuatro listas
  y, con la marca `0x834`, las vasijas salen sin premio (marca `0xFFFF`). Por eso se lee en vivo y no de una tabla. La casilla es la que
  tiene ese número en el byte 2 de la rejilla (`0x02010000`). En el mapa del mundo la rejilla es otra cosa: su único tesoro no se señala.
- **GS2**: lista de posiciones en `0x0202E008`: `u8 número, s16 x, s16 y`, fin `0xFF`. Vale también en el mapa del mundo. La rejilla NO
  sirve: los números bajos son además puertas. Escena y número de cada tesoro, en `events` de gs-chestdata.c (`cof8.py`).
- Altura del terreno (sube el punto en pantalla): clase = byte 3 de la rejilla (GS1) o `0x02024000 + casilla` (GS2); altura =
  `(s8) [0x0202C000 + clase * 4 + 1] * 8`. Coincide con la del personaje.
- La gema: dibujo de 16 x 16, puntero en `0x319CB0` (GS1 inglesa), `0x31C4B0` (GS1 española) y `0x311B10` (GS2).
- Se apagan en la página de cofres; `gsMarks` en config.ini.

## Nombres en el mapa del mundo (gs-placedata.c, `_drawPlaces` en gs-map.c)

- El código del mapa cargado en `0x02008000` empieza con siete rutinas (8 bytes cada una, dirección en +4): la 1 da la tabla de entradas,
  la 2 la de salidas, la 4 los sucesos.
- Entradas: 24 bytes, `u16 número, u16 0xFFFF, s32 x, s32 y (16.16)...`. Mundo: `0x0200D274` (GS1), `0x0200D990` (GS2).
- Salidas: u32 con `número << 20 | entrada << 12 | escena`; las palabras menores de `0x100000` son condiciones; fin `0x1FF`.
  Mundo: `0x0200DA24` (GS1), `0x0200E1D0` (GS2). La salida N del mundo está donde la entrada N, y su escena da el nombre del lugar.
- Kibombo no tiene salida directa: su posición es la entrada 27. Tabla generada con `lugares.py` (usa `mundos.py`).
- Lugares visitados: marcas `0x180 + n` (EWRAM `0x40`), el juego las guarda en la partida. GS1: `n` = zona (byte 1 de la tabla de escenas).
  GS2: `n` = byte 0 de la tabla `0x080F1140` (20 bytes por fila; +12 escena, +14 entrada o -1), que `0x080C9DE0` recorre en cada cambio de
  escena. Solo cuenta la escena exacta: a Daila se llega por la 13 y su fila es la 10. Por eso Daila e Idejima (sin fila) se ven siempre;
  el puente de Madra, las tierras del norte y la cueva de la aldea chamán usan la marca del sitio al que llevan.

## Muñecos y marcador del mapa (gsSkinHead en gs-skin.c)

- Cada dibujo es de 32 x 32 con la paleta común: byte < `0xE0`, un punto; desde `0xE0`, `byte - 0xDF` transparentes; `0`, fin.
  En GS1 llevan dos bytes a cero delante. Se llega por tablas de punteros de 32 bits.
- De frente: Isaac, puntero en `0x19BB04` (inglesa) y `0x19E304` (española); Félix, `0x307D94` (las dos).
- El marcador es su cabeza: las 15 primeras filas con dibujo y un borde oscuro añadido. Las caras dibujadas a mano de gs-ui.c solo quedan
  por si la ROM no es una conocida.

## Djinn que faltan (gs-hints.c, `_readLost` en gs-panel.c)

- Conseguido: marca `0x30 + 20 × elemento + número`, o que lo lleve alguien del grupo.
- Dónde está cada uno: muñecos en los datos de cada mapa, `u16 dibujo, u16 marca, u32, s32 x, y, z`. Dibujos `0x5A`-`0x5D` en GS1 y
  `0xF3`-`0xF6` en GS2 (Venus, Mercurio, Marte, Júpiter). Los del mapa del mundo están en los recursos 881 (GS1) y 1611 (GS2).
- Salen todos menos Spring y Shade (vienen con Piers) y Rime (Lemuria, solo por las guías). Coinciden con las pistas.
- La lista del segundo juego solo lleva los 44 suyos. El orden, más o menos el de la historia, está puesto a mano (`djtab.py`).

## Bestiario (gs-bestiary.c)

- Derrotados: marca `0x600 + enemigo` (EWRAM `0x40`), que el juego enciende al vencer y guarda en la partida; `enemigo` = fila + 8. En combate,
  el número de enemigo está en la ficha en `+0x128` (u8, GS1) y `+0x14A` (u16, GS2).
- Tabla (inglesa; la española con el desplazamiento de `gsRegionData`): GS1 `0x80EC8`, 165 filas de `0x54`; GS2 `0xB9E7C`, 379 de `0x4C`.
  Nombre de la fila 0: mensajes 655 / 902 (GS1 en/es) y 1068 / 1529 (GS2). Nivel 0 = fila sin usar.
- Fila: `+0xF` nivel, u16 desde `+0x10` PV, PP, ataque, defensa, agilidad; `+0x1A` suerte (u8). Después, GS1 / GS2: elementos (u8) `+0x34 / +0x2A`,
  ocho ataques (u16) `+0x38 / +0x2E`, monedas `+0x4C / +0x42`, objeto `+0x4E / +0x44`, probabilidad `+0x50 / +0x46`, experiencia `+0x52 / +0x48`.
- Elementos: GS1 `0x88E38`, GS2 `0xC6684`, 44 filas de 24 bytes; desde `+8`, poder y resistencia (u16) de Venus, Mercurio, Marte y Júpiter.
- Objeto: cae si `0x20000 >> n` > azar de 16 bits, o sea 1 de cada `2^(n-1)`. Leído en el código de GS1 (`0x080C269C`) y GS2 (`0x0812845A`, igual).

### Dibujos de combate (gsSkinEnemy en gs-skin.c)

| | GS1 en | GS1 es | GS2 en | GS2 es |
|---|---|---|---|---|
| Enemigos (8 bytes, por número) | `0xC7420` | `0xCB438` | `0x130D0C` | `0x130D24` |
| Dibujo -> recurso (u16 recurso, u16 dibujo) | `0x12FA0` | `0x127A0` | `0x2E91C` | igual |
| Medidas de los dibujos (20 bytes) | `0x185024` | `0x187824` | `0x300000` | igual |
| Tintes (5 de 256 bytes) | `0x92B8` | `0x8AB8` | `0x203A8` | igual |

- Enemigo: u16 dibujo (0 = ninguno); byte 3, bits 1-4 = tinte (0 = los colores originales; `n` = tabla `n - 1`).
- Medidas: ancho y alto en los bytes 0 y 1; `+12`, lista de punteros a las posturas si no van comprimidas (GS2: 538 y 579-585; sin tinte).
- Recurso: formato por bits (`gsUnpackSome`). Empieza con un u32 por postura (su lugar en los datos), hasta un 0. La postura 0 es la de espera, de frente.
- Cada postura, como los muñecos: de `0xE0` en adelante, puntos transparentes. Paleta general.
- Jefes en dos mitades de 64 x 64 (dibujo y el siguiente, a su derecha): 476 y 483 en GS1; 561, 579, 581, 583, 585, 631 y 638 en GS2.
- `docs/herramientas/enem.py` saca las hojas con todos.

En el panel de combate, los enemigos con ficha (`gsBestiaryHas`, por el número de su hoja) salen como botón y la abren (`gsBestiaryShowEnemy`).

En la ficha de un objeto, «Lo sueltan» abre la misma lista filtrada (`gsBestiaryShowItem`), del más fácil al más raro. Dos filas comparten ficha solo si son
iguales desde el nivel hasta el final: Poseidón (93 y 94) y Dullahan (210 a 212) tienen versiones con otros ataques.

## Reparto de la pantalla de abajo

Pestañas (`enum Tab`, gs-panel.c): Grupo (Combate al pelear), Djinn, Objetos, Mapa, Guía, Partida; cada icono con su nombre. Guía (`_drawGuide`)
abre el bestiario, los cofres (`gsChestsShowPlaces`), los Djinn que faltan y las invocaciones, con lo conseguido.
Reglas: título arriba (`_drawHead`), «Volver» siempre abajo a la derecha, relieve o flecha en lo que se puede tocar. Las listas abiertas
desde el mapa o el combate vuelven allí (`backTab`, `_leaveList`). El personaje elegido en Grupo es el que se ve luego en Objetos.

## Nombre y portada

La app se llama **Project Weyard** (`build.sh`: nombre del menú HOME y archivos `dist/ProjectWeyard.*`; el identificador `0xF6512` es el de antes, así
que se instala encima). Fondo, título e icono propios: `tools/portada/pinta.py` los pinta por capas (necesita numpy y scipy; sirve el Python de
`E:\AnimeStudio\ComfyUI_windows_portable\python_embeded`; con `CAPAS="logo icono"` solo esas) y `tools/portada/empaqueta.py` los pasa a `gs-cover.bin`.
Si cambia una imagen hay que ejecutar los dos y compilar; el icono lo recoge solo `tools/portada.py`.

`gs-cover.c` mueve las capas en la pantalla inicial (rayos, fuego de los faros, motas, destello) y, con la palanca 3D subida, pinta un segundo ojo;
fuera de la portada el 3D queda apagado. En la pantalla de abajo, el rótulo de cada juego sale de su ROM.

En la cima hay dos espadas cruzadas de diseño propio (`sword()` en `pinta.py`), sin personajes, para que la portada no use nada de los juegos. La firma
`/anriadev` va en la capa del logotipo, y el autor del menú HOME está en `build.sh`.

### Cartel del menú HOME

Modelo 3D propio: título con relieve, dos espadas y un sol. `tools/portada/cartel3d.py` pinta cada pieza con las funciones de `pinta.py`, saca su contorno, le
da grosor y deja `cartel3d.png` (textura) y `cartel3d.bin` (vértices e índices). `tools/portada.py` los mete en el `banner.cgfx` de mGBA, del que solo quedan
cabeceras y materiales: toda la geometría va en la sexta pieza (textura COMMON) y las otras cinco son un punto. No tiene animación. El emulador no enseña el menú
HOME; para verlo, `tools/portada/vercartel.py <banner.bnr> <salida.png>` desde la raíz del proyecto lee el archivo terminado y lo pinta.

El sonido del cartel es una fanfarria original: `tools/portada/melodia.py` la compone y sintetiza en `melodia.wav` (32 kHz, estéreo; el menú admite 3 segundos) y
`cwav()` de `tools/portada.py` la mete en el banner. Para cambiarla: editar las notas, ejecutar `melodia.py` (necesita numpy) y compilar.

Imagen promocional: `tools/portada/promo.py docs/promo/project-weyard.png` (1920 x 1080). La consola (`tools/portada/consola.png`) sale de una imagen que aportó
el usuario; paisaje y emblema son propios. Las pantallas son `docs/promo/arriba.png` y `docs/promo/abajo.png`, de cualquier tamaño; sin `arriba.png` se usa la portada.

## Torre de Weyard (gs-tower.c, gs-towerhub.c, gs-towerpage.c) y equipo propio (gs-gear.c)

Solo en el segundo juego, inglés y español (entre corchetes, la dirección española si no es la de `gsRegionData`).

- **Empezar un combate:** en calma, escribir el número de formación en el estado del campo (puntero en `0x0300006C`, +356, s16). El juego hace la transición y vuelve solo. Antes hay que mirar que +340..+366 esté a cero: ahí deja el juego lo que tiene pendiente.
- **Estado principal** (`0x02000420`): +8 escena y entrada de vuelta, +0x12 lo mismo para una derrota (−1: el último templo), +0x16 fondo del combate, +0x2E música, +0x6B tipo (2: sin huida), +0x76 resultado (−1 derrota, 999 huida).
- **Marcas:** 0x160 sin encuentros, 0x17C no se puede guardar, 0x17E sala de la arena (el menú solo deja los ajustes; la torre la apaga).
- **Formaciones** `0x12CE7C` [`0x12CE94`], 660 de 24 bytes: 5 enemigos u16, mínimos, máximos, colocación. La 1 es un Djinni que no sale nunca: ahí se copia la elegida. De la 245 en adelante son las de andar; las anteriores son jefes con guion (la 67 y la 114, Poseidón, es invulnerable) y una por enemigo para pruebas: muchas son de enemigos del primer juego que aquí **no tienen dibujo**.
- **Enemigos** `0xB9E7C`, 76 bytes: nivel +15, PV +16, PP, ataque, defensa, agilidad +24, monedas +66, objeto +68, probabilidad +70, experiencia +72. Se escalan en la ROM de la memoria y se dejan como estaban al acabar. Las curvas (`_scale`) están ajustadas a los enemigos del juego. Acciones por turno en +27.
- **Bando de los Djinn:** el juego pone a los Djinn enemigos (ids 9-66, unidad +298) del lado del grupo porque siempre pelean solos; con compañía no se retiran al caer y el combate no acaba. La torre los pasa al bando enemigo en cada fotograma. Agatio y Karst, filas 102 y 105, no pueden bajar de 1 PV: se usan la 103 y la 106. El escudo de Poseidón es el byte 2152 del estado de batalla (puntero `0x03000024`).
- **Regeneración** de los enemigos (+28): se cuenta de diez en diez PV por turno.
- **La partida queda a salvo:** al entrar se guarda en memoria el estado entero y al salir o cerrar el juego se carga. Dentro no hay guardado automático (`holdAutosave`), ni ranuras, ni estados. La marca `WTWR` y un número en `0x020003A0` (sin uso) avisan de que se ha cargado otra cosa: entonces la subida se acaba.
- **Lo que dura** va en `weyard-tower.sav`, junto a `config.ini` (`struct Kept`): los ocho personajes, objetos, Djinn, invocaciones, fragmentos, récord y premios entregados. En `config.ini`, solo `towerFloor`, para la pantalla de inicio. Se escribe en `.new` y se renombra.
- **Pisos, tienda e inventado:** los reparte `tools/torre/pisos.py` (`gs-towerfloors.h`, `gs-towergear.h`): 200 pisos, jefe cada 5, punto de guardado cada 10, los 235 enemigos distintos con dibujo; 48 objetos (8 son «eternos», pasados los 200), 24 Psinergias (3 por personaje) y 8 Djinn nuevos, en filas vacías. Los textos e iconos van entre `0xF7A000` y `0xFB7E00` de la ROM en memoria. `gsTextReplace` solo puede escribir parejas de letras que ya salgan en algún texto del juego.
- **Se entra** desde la pantalla de inicio (`gsTowerEnterSoon`): en cuanto hay una partida abierta y en calma.

### Recibidor (gs-towerhub.c, tools/torre/guiones.c)

- Es la sala de la arena del juego, escena 312 (entrada 1, la puerta; 0, delante de la reja). Se llega escribiendo escena y entrada en el estado principal y −1 en +344 del estado del campo.
- Sus guiones se cambian en la tabla de la sala, en RAM `0x0200A144` [+0x18], 12 bytes por fila, valor en +8. Los nuestros están en C, `guiones.py` los compila a `gs-towerscripts.h` y van en `0xFB8000` de la ROM en memoria; llaman a las rutinas del juego por la tabla de `0xFB7E00`. **Las rutinas del juego no conservan r4**: se compila con `-fcall-used-r4`.
- Los guiones y la torre se hablan por el buzón de `0x020003A8` (sin uso). Cada frase admite un solo número.
- Los diálogos sustituyen a otros del juego solo mientras se está dentro (`gsHubOpen` cambia los punteros de tres grupos de textos).
- **Tienda:** la del juego, entera (comprar, vender y reparar), con la fila 0 de su tabla (`0x10C3F4` [`0x110408`], 66 bytes por fila). Dentro, las monedas (`0x02000250`) son los fragmentos.
- La sala cura del todo al llegar: `_finish` apunta los PV y PP y `_welcome` los repone, más un 10 % (60 % tras un jefe). El sanador cobra 5 + 2 por piso.
- **Tablero de encima de la reja:** `0x02000510` (u16), hasta 999; solo se pinta al cargar la sala.

### Dificultad

El grupo empieza en el nivel 5. Nivel de los enemigos: `5 + 85·((piso−1)/199)^0,8`. Las curvas llevan cada dato a ese nivel y `_most` pone el tope (los jefes de un piso se reparten la vida); los enemigos normales suben además un 0,25 % de vida y un 0,15 % de ataque por piso. Medido en el PC con grupos equipados como al llegar a cada piso: los 200 pisos se pueden terminar en los dos idiomas; solo pulsando «Atacar» ganan los jefes grandes (95, 100, 130, 190); con curas y daño de magias simulados caen todos los medidos, salvo el 190, que cae en una de dos pruebas. Los pisos retocados a mano están en `mercies`, y la cura de los enemigos se limita a 1/12 de su vida. Es una simulación, no una persona jugando.

### Reglas, paradas, recompensas y torre sin fin

- **Pisos con regla** (`_rule`, desde el 13): los acabados en 3 y 8; pasado el 200, también en 6. Sin Djinn, sin Psinergia, acero, rápidos, veneno, oro y uno por elemento. `_twist` aplica regla, ayuda, vuelta sin fin y `mercies`.
- **Sin Djinn:** no basta con borrar la máscara de los que se tienen; se quitan de verdad (máscaras, cuentas y recuperación en `SIDE`), se recalcula y se devuelven al acabar (`_sleep`/`_wake`).
- **Elementos de los enemigos:** tabla `0xC6684`, 24 bytes por fila; poder en +8 y resistencia en +10, alternados por elemento. La fila de cada enemigo es el byte +42; el +43 lleva una marca aparte (leer los dos juntos pisa otra tabla).
- **Paradas:** piso acabado en 2, cofre (solo la primera vez); en 4, mercader raro; en 7, fuente que cura del todo.
- **Tras un jefe** (`_offer`/`_choose`): objeto, fragmentos o ayuda hasta el siguiente punto de guardado; la ayuda se pierde al caer. Hasta elegir no se sigue subiendo. Sin hueco, la oferta espera.
- **Diario:** enemigos y jefes de la torre, 18 logros y mejor tiempo por jefe. El juego no lleva una cuenta de turnos fiable: se mide en fotogramas de combate.
- **Sin fin** (201 a 999): `_like` baraja los 200 pisos en cada vuelta, siempre igual (jefes con jefes; los dragones, cada 100; el 999 es el dragón final). +0,15 % de vida por piso (el tope de PV del juego es 16383). El mercader vende ahí los seis objetos que suben datos, a 5000. Objetos «eternos» cada 25 pisos, del 225 al 400.
- **`weyard-tower.sav`** creció de 3000 a 3276 bytes; los antiguos se aceptan y se amplían.
- **Tienda:** fila = 32 objetos + tipo u16 (0 objetos, 1 armas, 2 armaduras, 3 especial). El tipo 0 usa las frases 4770 en adelante (+467 en español), no las 4684. Solo se reparan los objetos con el byte +12 de su fila a 2 (los que pueden romperse); con los demás el tendero se niega, como en el juego.
- El guion de la reja avisa a la torre (`WANT_CLIMB`) **antes** de abrirla: si no, una A de más abre el menú del juego y la subida se queda a medias.
- **Fuerza de cada jefe** (`forces`, y `lateForces` del 201 al 400): ataque, poder de sus habilidades y de su elemento; desde 150, un turno más, y otro cada 50. Después del 400 sube un 0,35 % por piso; los enemigos normales sin fin empiezan en 1,6. Se calibró jefe a jefe midiendo el daño que hace en un combate entero (en % de la vida de cuatro): objetivo de 50 a 235 entre el 5 y el 200, y de 210 a 280 en la primera vuelta. Un piso normal hace unos 30. Desde el 500 aproximadamente, un grupo sin mejoras ni objetos eternos pierde.
- **Combates interminables:** se cambian por un ataque los efectos de habilidad 0x57 (Danza regenerativa) y, pasado el 60, 0x32 y 0x33 (pedir refuerzos). Las esferas del Mago Estelar (370-373) no reciben turnos extra.
- **Billetes de juego:** la rutina de la tienda que los da (`shopTicket`) se anula dentro de la torre.

### Dibujos de enemigos e iconos en la interfaz

- `gsUiEnemy` guarda los 16 últimos en una textura aparte (256 × 512, se crea al usarse), los encoge si no caben y puede pintar solo la sombra. En una pantalla no puede haber más de 16.
- Djinn por su número de enemigo: GS1 158, 161, 165, 168; GS2 9, 23, 38, 52 (Venus, Mercurio, Marte, Júpiter).
- GS2: las filas 350, 362-364, 366, 367 y 369 (formas del jefe final) no llevan dibujo; `gsBestiaryPicture` usa el de otra con el mismo nombre.
- Iconos de las reglas, ayudas y logros de la torre: por su número de objeto o de Psinergia, en `gs-towerpage.c`. Los de fragmento, estrella y demás son del segundo juego (la torre solo existe en él).
- Panel de combate: `_foeH` da la altura de cada enemigo según cuántos sean (62, 50 o 37 puntos); derribado sale en sombra.
- Bestiario: `order` deja seguidas las filas del mismo nombre y la lista enseña una por nombre (`_heads`), con cuántas formas hay; las fichas se recorren todas. Los recuentos no cambian.
- Torre: `TOWER_PAGE_HELP` sale sola una vez por sesión mientras no haya récord; luego, en Diario > Ayuda.

### Resumen de tramo de la torre

- `struct GsTowerLap` (en memoria, no en el archivo) acumula lo del tramo en curso: pisos, segundos de combate, enemigos, fragmentos (premio, cofre y recompensa elegida), experiencia, nivel antes y despues y lo conseguido. Empieza con el primer combate y se borra al perder, al cambiar de tramo o al empezar el siguiente.
- `gsTowerLap()` lo da solo con el tramo superado y la recompensa del jefe ya elegida; `gsTowerCalls()` hace que el panel salte a la torre.
- El mejor tiempo de cada uno de los 20 primeros tramos va en `Kept.laps`, dentro de los 64 bytes libres: el archivo mide lo mismo y los de antes valen.
- `gsSpellsReload()` vuelve a leer la tabla de Psinergias despues de `gsTowerLoadGame`, que pone las suyas; antes sus iconos salian mal en el panel.

### Reto diario de la torre

- Un combate al dia, aparte de la subida: no cambia piso, tramo, ayuda ni PV y PP. Se abre con el piso 10 superado y empieza desde la pagina (`gsTowerDare`), sin pasar por el circulo.
- Dentro de `gs-tower.c` es el piso `DAILY` (2000): `_like`, `_isBoss` y `_rule` salen del dia (`time() / 86400`, la consola da hora local) y la fuerza, de `kept.height`, el record que habia al ver el reto por primera vez ese dia. Las diez reglas salen en diez dias, sin repetir de un dia a otro.
- Premio: `DAILY_PAY` (5) pisos, +10 % por dia seguido hasta siete, y cada siete un objeto que sube un dato (191-196). Con todo lleno, el doble de fragmentos.
- En el archivo: `day`, `height`, `dayWon`, `streak`, `streakBest`, `dailies`, 12 de los 24 bytes que quedaban libres.
- Los dialogos nuevos son los tres ultimos de `more` en `gs-towerhub.c`; el guion `report` se compila con `tools/torre/guiones.py`.
- El reloj de la consola se puede cambiar: si hay coliseo, el servidor tendra que poner la fecha.

### Coleccion de la torre

- `_fillAlbum()` (gs-tower.c) junta al cargar el juego las 423 piezas: 319 objetos (tienda, jefes y los que suben un dato), 24 Psinergias inventadas y 80 Djinn, con el sitio de donde sale cada una. `gsTowerAlbum()` las da por clases.
- No añade nada al archivo: sale de `kept.found`, `kept.djinn` y las Psinergias aprendidas del grupo.
- Paginas `TOWER_PAGE_ALBUM` y `TOWER_PAGE_SHELF`, desde el diario, que ahora son cuatro botones de dos en dos.

### Mejorar equipo en la torre

- El juego solo guarda de cada pieza su numero, asi que las mejoras (0 a 5) van por objeto y valen para todas las iguales. `gsGearForge()` cambia su fila en la ROM en memoria: +5 % de ataque y defensa por mejora, y al menos un punto. `gsGearOpen(false)` la deja como estaba.
- Precio: el de la tienda x (mejora siguiente) / 2; de +0 a +5, siete veces y media el precio.
- `Kept.forged`: medio byte por objeto, al final. El archivo pasa de 3276 a 3532 bytes; se siguen leyendo los de 3276 y los de la primera version. Una version anterior del programa NO lee los de 3532.
- Pagina `TOWER_PAGE_FORGE`, la otra pestaña de la tienda.

### Modo dificil de la torre

- `Kept.hard` y `Kept.medals` (40 bits), sacados de `later`: el archivo mide lo mismo. Se abre con el record en 10 o mas.
- Enemigos: PV x1,35, ataque y magia x1,2 (`_force`), agilidad x1,1. `_hurry` usa `_baseForce`: no gana turnos. El reto diario no cambia (`_hard(DAILY)` es falso).
- Premios: fragmentos del combate x2; la primera medalla de cada jefe da la recompensa como si fuera nuevo (`kept.fresh` bit 1).
- `gsTowerHard()`: a medio tramo vuelve a su principio. Boton arriba en la pagina principal; medallas en Jefes; 4 logros mas (24).
- Medido con el robot que solo ataca (sin Psinergia, Djinn ni mejoras): recibe entre 1,1 y 2,2 veces mas. En dificil pierde en los jefes 75, 175, 200, 250 y 300.

### Coliseo (aplazado; solo estudiado, sin codigo ni pruebas)

Leido en un estudio publico del codigo del segundo juego (PascalPixel/alchemy, `games/tla/src/battle`: battle_run.c, battle_turn.c, battle_link.c). Falta comprobarlo en las ROM.

- El juego ya trae el combate por cable, 3 contra 3, con los dibujos de los personajes en el lado rival: marca 0x16C y numero de rivales en el byte de marcas 0x3F0.
- `btRun` copia las fichas rivales (6 x 0x14C) de un almacen de la sala (`ActorSpriteSlots`; direccion por localizar) cuando `isLink` (+68 del estado de batalla) ya vale 1. La cuarta ficha hace de lista de Djinn en recuperacion del rival.
- Idea: hacer de cable desde la app. Anular `btLinkBattleSyncTurn` y `btLinkBattleWaitSync` (devolver 0) y cambiar `btAppendLinkedActions` por un guion nuestro que espere a que la app escriba las ordenes del rival.
- Orden (16 bytes): unidad, hueco, prioridad, orden (0 atacar, 1 Psinergia, 2 objeto, 3 defender, 5 Djinni = elemento << 8 | numero, 6 invocar), parametro, objetivo (0x100 | puesto del grupo, 0x180 | puesto del rival), alcance, numero de accion.
- El reloj de 15 s solo empieza si el otro lado escribe "EDVS": sin tocarlo, no sale.
- La busqueda por los textos "EXEC" dio datos, no codigo: las rutinas siguen sin localizar en las dos ROM.
- Los equipos de otras personas son datos de fuera: habria que validar todo (objetos, niveles, Psinergias, nombres) y recalcular los datos con las rutinas del juego. Las mejoras +1 a +5 son de cada consola: decidir si cuentan.

### Pulido de la torre: copia, ayuda y dificultad

- **Copia del avance**: si `weyard-tower.sav` es de una version anterior (3000 o 3276 bytes), antes de escribir el nuevo se copia a `weyard-tower-<bytes>.sav` (`_keepOlder`). Para volver a la version anterior: quitar el nuevo y devolverle el nombre a la copia.
- **Ayuda**: dos paginas de siete lineas (`HELP_ROWS`, `HELP_PAGES`).
- **Medidas**: el simulador compartia la carpeta de guardado entre peleas simultaneas, asi que las cifras anteriores tomadas en paralelo no son fiables (las de "Dificultad" y "Modo dificil" pueden estar afectadas). Ahora cada pelea va en su carpeta (`una.sh`) y con azar distinto (`AZAR`).
- Jefe del 250 (indice 37, el del 190): `lateForces` 237 -> 140; antes se perdia siempre. En dificil, el dragon final (piso 200 y sus vueltas) sube la mitad que los demas (`_harder`): vida x1.175, fuerza x1.1.
- Normal sin mejoras, 2 o mas peleas por jefe: del 5 al 400 se ganan todos al menos una vez; a veces se pierden 190, 275, 300 y 350. Mejoras +5: entre un 10 y un 20 % menos de daño. Dificil +0: 75 y 100 ganados, 200, 250 y 300 a veces.
- El 140 (Mago Estelar) puede eternizarse si solo se le pega a el: cura y se protege con las esferas. No es un cuelgue.

### Torre sin partida guardada

- Quien camina no siempre es Felix: su numero esta en el estado principal +0x34 (4 Felix, 5 Nadia al empezar la historia). El guion de la reja movia siempre al 4: con Nadia acababa sin mover a nadie, el circulo se disparaba otra vez, pasaban los 600 fotogramas de `START_PATIENCE`, la torre quitaba sus enemigos y salia el Djinni de la formacion 1, sin vuelta. Ahora `guiones.c` usa ese numero, y al agotarse la espera se borra el encuentro pedido.
- `_boot()`: si la memoria de guardado no tiene ningun bloque «CAMELOT» y no hay escena abierta, la torre reinicia el juego y lo empieza sola (START, A, B, B, B), al doble de velocidad. Reintenta a otro ritmo a los 1200 fotogramas, cuatro veces. Entra en la escena 5. `borrowed`: nombres del juego por defecto, y al salir se reinicia en vez de volver a esa partida.
- Prueba: `tools/torre/prueba6.c` (arranque sin guardado; `DESFASE` y `LENTO` cambian el ritmo).

### La torre, juego aparte (sustituye a lo anterior sobre entrar desde la partida)

- `gsTowerOpen(true)` antes de `mGUIRun`, con `runner->alone`: no se abre el .sav (va uno en memoria), ni el estado automatico, ni trucos, copias, ranuras o traspaso, y no se guarda nada de eso. Favoritas propias (`gsFavoritesTower`). Solo escribe `weyard-tower.sav`, `towerFloor` y sus favoritas.
- Con `gsTowerOpen(false)` la torre no existe y la ROM del segundo juego no se cambia en nada.
- `_boot()` empieza siempre una partida que no se guarda; si se reinicia estando dentro, vuelve a entrar sola. Nombres por defecto. Salir (`gsTowerLeft` -> `runner->finish`) devuelve a la pantalla de inicio.
- En la torre no salen cofres ni Djinn que faltan (Guia, Djinn y mapa).
- Comprobado con huellas md5 de toda la carpeta antes y despues de jugar: solo cambian los archivos de la torre.

### Vida de los enemigos al ganar

Unos 60 fotogramas despues de caer todos, el juego vuelve a poner al maximo la vida del primer hueco de enemigos, hasta que se cierra el combate. El panel lo tapa (`_watchFoes`/`_keepBeaten` en `gs-panel.c`): vistos todos a 0 tres veces seguidas, se quedan derrotados. Se olvida al acabar, al cargar una ranura (`gsPanelJumped`) o si vive alguno de otra forma.
En la torre el mapa no tiene "Ver mundo".

### Interfaz de la torre: todo tocando

- `gsTowerClimb`, `gsTowerHeal` y `gsTowerBuy` piden lo mismo que el circulo, el sanador y el tendero; se hace en `_attend`, y si en `PATIENCE` fotogramas el juego no queda en calma, se olvida.
- Con un menu o un dialogo abiertos mas de `RESTLESS` fotogramas (`gsCallCalm` falso; andar no cuenta), los botones se apagan y se avisa.
- `gs-towerpage.c`: pagina principal con Luchar y Curar; al tocar un piso del camino se cuenta que hay (`_tellFloor`); `TOWER_PAGE_PARTS` para elegir tramo, modo dificil y resumen; ayuda en tres paginas. En la torre las pestañas se llaman Torre y Ajustes.

### Invocaciones, eventos y ruleta de la torre

- **Invocaciones:** se empieza con las 4 de un Djinn (`GS_TOWER_BASICS`); las otras 25 las guardan jefes (`summons` en `pisos.py`, del 10 al 195). Lo aprendido vive en `kept.known`, NO en la RAM: al empezar cada combate, y cuando cambia quien pelea, el juego rehace los 16 bits bajos de `0x0200024C` con las que se pueden pagar (rutina en `0x08118F6C`). `gsTowerRun` los recorta con `kept.known` en cada fotograma de combate y los repone en la sala. `gsSummonsRead` usa `gsTowerSummons()` en la torre.
- **Djinn:** 44 con piso (4 para empezar, uno por jefe); los otros 36, sueltos (`SOURCE_WILD`).
- **Eventos** (`_happen`): tras ganar un piso que no sea de jefe, 35 %, seguro al quinto sin nada. Djinni salvaje 65 %, jefe errante 20 % (desde el 10), ladrones 15 %. Piso falso `EVENT` 2001, mismo camino que el reto (`trial`): vida entera, al perder no se pierde nada. Se va al subir otro piso. Repitiendo pisos 20 o mas por debajo del record casi siempre sale repetido. Un jefe vencido por primera vez en dificil da un Djinni que falte.
- **Ruleta:** `slots[]` (8 premios, suman 100). Premios nuevos los lunes (`_week`, `_newWheel`), segun `kept.luck` y el record. La tirada de cada dia esta echada de antemano: cerrar y volver no la cambia. Repetido: fragmentos (`_repeated`). Sin hueco para un objeto, la tirada no se gasta.
- **Guardado:** 3596 bytes; los de 3532 se pasan solos (`_relearn` recalcula las invocaciones por el record: quien tenia las 16 primeras pierde las de jefes no vencidos).
- Prueba: `tools/torre/prueba7.c` (`H` prepara `PISO`, `v` fuerza evento `EV`, `e/E/z/B` lo pelea, `r` ruleta `DIAS`, `s` reparto, `D` reto; `VIEJO` no borra lo guardado).

### Quién camina por la torre
- `0x02000454` (u32): personaje que camina (0 Isaac … 7 Piers). Se escribe en `_travel`, antes de cargar la sala; vale cualquiera de los ocho.
- La elección va en `Kept.walker` (personaje + 1; 0 = Jenna, como antes), en uno de los bytes libres: las partidas anteriores siguen valiendo.
- Pose 9 (la de entrar en una sala; tablas en `0x08300000 + n * 20 + 16`, iguales en en/es): solo está bien en Isaac, Felix y Jenna. Garet e Iván la tienen vacía, Mía pide el dibujo 81 y solo tiene 78 (se cuelga), Sheba está tumbada y Piers asiente sin parar. `gsHubOpen` pone a esos cinco la pose 1 (quieto, parpadeando) mientras se está en la torre.
- Piers: la recepcionista (fila 8) lleva el bit 0 del byte 23, «usar los dibujos del anterior de la lista». Solo está ese anterior (7) si camina Piers, y salían iguales. `gsHubOpen` anula esa mirada (`0x080CA82A` en, `0x080D382A` es).

### Aspecto de la pantalla táctil (repaso)
- Colores con significado (`gsUiPanel`): rojo luchar o sin vuelta atrás, verde comprar/curar/usar, dorado premio, claro elegido, apagado no se puede. `gsUiBadge` (!) donde hay algo pendiente.
- `gsUiScene`: sala de piedra dibujada con rectángulos detrás de los enemigos. `gsUiBack`: todos los «Volver».
- Torre: principal con escena, senda y seis puertas (`DOOR_*`); tienda de 5 x 2 y Mejorar de 8, con su botón de pagar (un toque elige, el botón paga); «Otros pisos» con el jefe del final de cada tramo (`gsTowerGuard`).
- Objetos: cuadrícula de 5 x 3 en los dos juegos y en la torre.
