# Slug Extra Advance

*[In English](README.md)*

**Metal Slug Advance** (Game Boy Advance, 2004) en Windows, con lo que tenían los juegos de arcade. Beta 0.9.

Es un proyecto de fans, sin fines de lucro y sin relación con SNK ni Nintendo. **Aquí no está el juego ni ninguna parte de su ROM**: el
instalador arma el juego en tu PC con la ROM y la BIOS que sacaste de tu propio cartucho y tu propia consola.

## Qué tiene

- Los 320x224 del arcade en lugar de 240x160, con una cámara propia y hasta la frecuencia de tu pantalla.
- Dos jugadores en una misma PC, y el segundo entra cuando quiera.
- Cuatro modos: ORIGINAL, como era; ARCADE; MS6-MS7, con dos armas, Rush Blaster y las habilidades de cada soldado; y CUSTOM, regla por regla.
- Contenido que el juego tenía y nunca usó: dos niveles bajo el agua, objetos por puntos, Hyakutaro y más.
- El Slug Mariner y el Slug Copter, las armas grandes y soldados que engordan.
- Rebobinado, guardado automático, 43 logros, tablas de puntajes, pantallas para las 100 cartas y los 100 prisioneros, y controles a gusto.
- Un editor de quién sale y dónde, en este repositorio (`editor.cmd`).

Los sprites y sonidos de arcade y la música remasterizada son complementos que vienen aparte. Sin ellos, el juego se ve y suena como en la GBA.

## Para jugar

Necesitas Windows 10 u 11 de 64 bits, la ROM de la versión **europea** (SHA-1 `0719aee29b0da365e7ad52bb0ae9545bcd377152`) y la BIOS de la GBA
(SHA-1 `300c20df6731a33952ded8c436f7f186d25d3492`). No las pidas aquí.

1. Descarga `SlugExtraAdvance-Setup-0.9.0.zip` desde los releases de esta página, y los complementos si los quieres.
2. Extrae todo en una carpeta, deja los .zip de los complementos junto a `Setup.exe` y ábrelo.
3. Elige tu ROM y tu BIOS y presiona Instalar. Compila el juego en tu PC, en uno o varios minutos.

Una actualización encuentra el juego que ya está y tarda segundos. Windows puede avisar que el programa no está firmado: `SHA256.txt`, en el
release, dice si lo que descargaste es lo que se publicó.

| | Teclado | Mando de Xbox |
|---|---|---|
| Moverse | WASD | Cruceta o palanca |
| Saltar, disparar, granada | K, J, L | A, X, B |
| Cambiar de arma | E | RB |
| Start | Enter o Escape | Start |

Todo se puede cambiar en las opciones, CONTROLS.

## Para reportar un error

Presiona F9 cuando lo veas y otra vez cuando termine, y escribe qué pasó. Después, «Reportar un error» en el launcher arma un .zip pequeño con ese
momento, sin nada de la ROM ni tu nombre. Guárdalo: el Discord del proyecto, a donde va, abre **próximamente**.

## Créditos y licencia

Metal Slug, sus personajes, arte, música y sonidos son de SNK. [CREDITS.md](CREDITS.md) nombra a quien ripeó o dibujó cada hoja, a los autores de
la música y lo que se consultó: gracias a todos. El port es de **nahuelx32**, con la ayuda de Claude, de Anthropic.

Funciona sobre **GBARecomp**, de Matthew Stanley, con la licencia
[PolyForm Noncommercial 1.0.0](https://polyformproject.org/licenses/noncommercial/1.0.0), y `patches/` son cambios a él. El código de este port se
da con esa misma licencia: se puede usar, cambiar y compartir, pero no por dinero. `src/third_party` tiene la suya.
Cómo se compila está en el [README](README.md) en inglés.
