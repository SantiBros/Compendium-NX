COMPENDIUM {VERSION} - Persona mod manager for Nintendo Switch
https://github.com/SantiBros/Compendium-NX
(Español más abajo)

Installs and manages mods for Persona 5 Royal on a Switch with Atmosphère, and builds the game's
PATCH1.CPK with your mods on the console itself. No PC needed. Unofficial fan project: no game files
are included, you need your own copy of the game.

INSTALL
1. Copy the "switch" folder from the zip to the root of your SD card. It joins the switch folder
   that's already there, and Compendium ends up in switch/Compendium/.
   On a Mac, Finder replaces folders instead of joining them: there, open the zip's switch folder and
   copy just the Compendium folder into the switch folder of your SD card.
2. Hold R while starting any game to open the Homebrew Menu, and choose Compendium.
3. On Browse, press A on a mod, then A on its file. Press + to close the app and start
   Persona 5 Royal: your mods are in. Hold L while starting the game to play once without mods.

RECOMMENDED, ONCE (and again after each game update)
Close Compendium, hold L and R while starting Persona 5 Royal until the Homebrew Menu opens, then open
Compendium. It reads the game's own PATCH1.CPK, so its files are kept in the one built for your mods,
and the game's own files some mods change in parts (tables for Aemulus' table patches, containers for
files that go inside a .PAK, text and sprites English mods bring), so those mods are adapted too.

YOUR LANGUAGE
Most mods only bring English files. Compendium also puts them where the game looks in your language
(the console's: Spanish, French, Italian or German), so they work there too, and what they didn't
change (dialogs, names, tables, sprites) is the game's own in your language: only what a mod wrote
stays in English. Settings > Game language changes it; "Use mods made for other languages" turns it
off.

UPDATING
From the app: Settings > Update Compendium (it also tells you when a new version is out). Or copy the
new zip's switch folder over the old one. Your mods, load order and settings are kept.

MOVING AROUND
ZL / ZR change the page (the tabs at the top). A picks, B goes back, + closes the app.

MUSIC
Put your own songs (MP3, OGG, FLAC or WAV) in switch/Compendium/music/p5r: they play while you use the
app, in a new random order every time you open it. No music comes with the app. Settings > Music turns
it on or off, changes the volume and skips songs. Songs can also come from a folder of yours on MEGA
(Settings > MEGA folder): read-only, no sign-in or password, the link kept encrypted on the console.
Guide: https://github.com/SantiBros/Compendium-NX/blob/main/docs/MEGA.md

THIS FOLDER
  Compendium.nro   the app
  inbox/           put .zip, .7z, .rar or .cpk mods here to install them from Add mods
  music/p5r/       your songs for the background music
  music/mega/      songs downloaded from your MEGA folder (made by the app)
  library/         a copy of every installed mod (made by the app)
  log.txt          what the app did and any errors: attach it to bug reports
  README.txt       this file
  LICENSES.txt     Compendium's license (GNU GPL v3) and the open-source components it uses

PROBLEMS
- A mod doesn't show: check it's on in My mods and above mods marked with a warning sign, then
  Settings > Build the game's mod files again.
- Atmosphère error with Program ID 010041544D530000: turn off background add-ons in Settings and restart.
- Can't reach GameBanana: check the console's date and time, then the Wi-Fi.
- More help: https://github.com/SantiBros/Compendium-NX/blob/main/docs/INSTALL.md#troubleshooting
- Bugs: https://github.com/SantiBros/Compendium-NX/issues (attach log.txt; never attach game files)

Support the project: https://ko-fi.com/santibros
Source code: https://github.com/SantiBros/Compendium-NX
Persona is a trademark of ATLUS. Not affiliated with ATLUS, SEGA, Nintendo or GameBanana.


----------------------------------------------------------------------------------------------------
COMPENDIUM {VERSION} - Gestor de mods de Persona para Nintendo Switch

Instala y gestiona mods de Persona 5 Royal en una Switch con Atmosphère, y arma el PATCH1.CPK del
juego con tus mods en la propia consola. Sin PC. Proyecto no oficial hecho por fans: no incluye
archivos del juego, necesitas tu propia copia.

INSTALAR
1. Copia la carpeta "switch" del zip en la raíz de tu tarjeta SD. Se une a la carpeta switch que ya
   está, y Compendium queda en switch/Compendium/.
   En un Mac, Finder reemplaza las carpetas en vez de unirlas: ahí, abre la carpeta switch del zip y
   copia solo la carpeta Compendium dentro de la carpeta switch de tu tarjeta SD.
2. Mantén R al abrir cualquier juego para que aparezca el Homebrew Menu, y elige Compendium.
3. En Browse, pulsa A en un mod y luego A en su archivo. Pulsa + para cerrar la app y abre
   Persona 5 Royal: tus mods ya están. Mantén L al abrir el juego para jugar una vez sin mods.

RECOMENDADO, UNA VEZ (y otra después de cada actualización del juego)
Cierra Compendium, mantén L y R al abrir Persona 5 Royal hasta que aparezca el Homebrew Menu, y abre
Compendium. Lee el PATCH1.CPK original del juego, para conservar sus archivos en el que arma con tus mods,
y los archivos del propio juego que algunos mods cambian por partes (tablas para los parches de
tablas de Aemulus, contenedores para los archivos que van dentro de un .PAK, textos y sprites que traen
los mods en inglés), para adaptar también esos mods.

TU IDIOMA
La mayoría de los mods solo traen archivos en inglés. Compendium también los pone donde el juego busca
en tu idioma (el de la consola: español, francés, italiano o alemán), así funcionan también ahí, y lo
que no cambiaron (diálogos, nombres, tablas, sprites) es lo del propio juego en tu idioma: solo lo que
escribió un mod sigue en inglés. Settings > Game language lo cambia; "Use mods made for other
languages" lo desactiva.

ACTUALIZAR
Desde la app: Settings > Update Compendium (también te avisa cuando sale una versión nueva). O copia la
carpeta switch del zip nuevo sobre la anterior. Tus mods, el orden de carga y los ajustes se conservan.

MOVERSE
ZL / ZR cambian de página (las pestañas de arriba). A elige, B vuelve atrás, + cierra la app.

MÚSICA
Pon tus propias canciones (MP3, OGG, FLAC o WAV) en switch/Compendium/music/p5r: suenan mientras usas la
app, en un orden aleatorio nuevo cada vez que la abres. La app no trae música. En Settings > Music
puedes activarla o desactivarla, cambiar el volumen y pasar de canción. Las canciones también pueden
venir de una carpeta tuya en MEGA (Settings > MEGA folder): solo de lectura, sin iniciar sesión ni
contraseña, con el enlace guardado cifrado en la consola.
Guía: https://github.com/SantiBros/Compendium-NX/blob/main/docs/MEGA.es.md

ESTA CARPETA
  Compendium.nro   la app
  inbox/           pon aquí mods .zip, .7z, .rar o .cpk para instalarlos desde Add mods
  music/p5r/       tus canciones para la música de fondo
  music/mega/      las canciones bajadas de tu carpeta de MEGA (la crea la app)
  library/         una copia de cada mod instalado (la crea la app)
  log.txt          qué hizo la app y cualquier error: adjúntalo a los reportes de errores
  README.txt       este archivo
  LICENSES.txt     la licencia de Compendium (GNU GPL v3) y los componentes de código abierto que usa

PROBLEMAS
- Un mod no aparece: comprueba que esté activado en My mods y por encima de los mods marcados con un
  signo de advertencia, y luego Settings > Build the game's mod files again.
- Error de Atmosphère con Program ID 010041544D530000: desactiva los complementos en segundo plano en
  Settings y reinicia.
- No conecta con GameBanana: revisa la fecha y la hora de la consola, y luego el Wi-Fi.
- Más ayuda: https://github.com/SantiBros/Compendium-NX/blob/main/docs/INSTALL.es.md
- Errores: https://github.com/SantiBros/Compendium-NX/issues (adjunta log.txt; nunca adjuntes archivos del juego)

Apoya el proyecto: https://ko-fi.com/santibros
Código fuente: https://github.com/SantiBros/Compendium-NX
Persona es una marca registrada de ATLUS. Sin relación con ATLUS, SEGA, Nintendo ni GameBanana.
