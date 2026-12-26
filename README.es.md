<div align="center">

[![English](https://img.shields.io/badge/lang-English-1c2233?style=for-the-badge)](README.md)
[![Español](https://img.shields.io/badge/idioma-Espa%C3%B1ol-dc1e2e?style=for-the-badge)](README.es.md)

<img src="docs/images/banner.jpg" alt="Compendium, un gestor de mods de Persona para Nintendo Switch: homebrew no oficial que arma el CPK del juego en la consola" width="100%">

# Compendium: gestor de mods de Persona para Nintendo Switch

**Una app homebrew no oficial que instala y gestiona mods de los juegos Persona, desde la propia Switch.**<br>
Explora GameBanana, elige un mod y Compendium arma en la consola el archivo `.CPK` que lee Persona 5 Royal.
Sin PC, sin CriPakTools, sin copiar carpetas a mano.

[![Última versión](https://img.shields.io/github/v/release/SantiBros/Compendium-NX?include_prereleases&style=for-the-badge&label=descargar&color=dc1e2e&logo=github&logoColor=white)](../../releases)
[![Descargas](https://img.shields.io/github/downloads/SantiBros/Compendium-NX/total?style=for-the-badge&label=descargas&color=1c2233)](../../releases)
![Estado: en pruebas](https://img.shields.io/badge/estado-en%20pruebas-d29922?style=for-the-badge)
![Homebrew de Nintendo Switch](https://img.shields.io/badge/Nintendo%20Switch-homebrew-1c2233?style=for-the-badge)
![Persona 5 Royal](https://img.shields.io/badge/juego-Persona%205%20Royal-1c2233?style=for-the-badge)
![Atmosphère](https://img.shields.io/badge/CFW-Atmosph%C3%A8re-1c2233?style=for-the-badge)
[![Licencia: GPL v3](https://img.shields.io/badge/licencia-GPL%20v3-1c2233?style=for-the-badge)](LICENSE)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-apoya%20el%20proyecto-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/S4I32A0WMU)

[Instalación](#cómo-instalar) · [Uso](#uso) · [Qué mods funcionan](#qué-mods-funcionan) · [Estado](#estado) · [Preguntas frecuentes](#preguntas-frecuentes) · [Solución de problemas](docs/INSTALL.es.md#solución-de-problemas) · [Cambios](CHANGELOG.md) · [Cómo funciona](docs/TECHNICAL.md)

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/S4I32A0WMU)

</div>

> [!IMPORTANT]
> **No se incluye ningún archivo del juego, ni en este repositorio ni en las versiones publicadas.** Necesitas
> tu propia copia de *Persona 5 Royal* para Nintendo Switch. Los mods son de sus autores: Compendium los
> descarga de donde se publican (GameBanana, GitHub) y no aloja ninguno. Por favor, no pidas archivos del juego
> en los issues.
>
> Compendium funciona en la **Switch** e instala mods en la **versión de Switch** del juego. Puede adaptar
> muchos mods hechos para la versión de PC ([cuáles](#qué-mods-funcionan)), pero no modifica el juego de PC.

> [!NOTE]
> **Probada en una Switch.** Compendium explora GameBanana e instala mods en una Switch Lite. Las pruebas ahí
> encontraron dos errores, ya arreglados: en la 0.0.1 fallaban las instalaciones, y en la 0.0.2 no se aplicaban los
> mods hechos para armarse con la herramienta de CriWare en un PC, como el que trae la intro de Persona 5. Sigue
> siendo una versión de prueba: haz copia de tus partidas, usa emuMMC y [cuéntanos](#se-buscan-testers) cómo
> funcionan tus mods en el juego.

> [!TIP]
> **Novedades de la 0.0.6: los mods en inglés conservan tu idioma, y los mods que cambian el mismo texto
> funcionan juntos.** Con el juego en español, francés, italiano o alemán, un mod hecho para el juego en inglés traía
> todos sus textos en inglés, incluso las líneas que nunca tocó. Ahora todo lo que un mod no cambió es el texto del
> propio juego en tu idioma: diálogos (`.bmd`, y los textos dentro de los scripts `.bf`), nombres de habilidades,
> objetos y Personas (`NAME.TBL`), tablas (`.ftd`, `.ctd`) y las partes de las hojas de sprites (`.spd`) que no tocó.
> Solo lo que el propio mod escribió sigue en inglés. Dos mods que cambian el mismo archivo de texto o la misma hoja
> de sprites se juntan diálogo por diálogo y textura por textura, como hace Aemulus en un PC, así funcionan los dos en
> lugar de solo el de arriba; las texturas y sprites sueltos para una hoja de sprites (los de Aemulus y los del
> emulador de SPD de la versión de PC) entran en la del juego. Y una fuente hecha para inglés ya no se usa donde
> mostraría letras equivocadas (á, é, ñ…). Los scripts (`.bf`) que cambian varios mods también funcionan juntos
> cuando solo uno cambió el código. Hay un menú nuevo, rojo y negro con palabras grandes inclinadas, y esta versión se probó con 29
> mods reales de GameBanana, de Switch y de PC, lo que encontró y arregló varios problemas
> ([registro de cambios](CHANGELOG.md)). En **Settings → Menu design** eliges entre ese (New Design) y el de
> antes (Classic Design). Si tu 0.0.6 no abre con ese menú principal, es una compilación anterior: descárgala otra vez.
>
> **También en la 0.0.6: funcionan los mods hechos para otro idioma, otra versión u otra herramienta, y la música puede venir de
> MEGA.** Los archivos en inglés de un mod también se usan con el juego en otros idiomas (por eso la intro de Persona 5
> no aparecía con el juego en español), se aplican los parches de tablas y binarios de Aemulus, los archivos que van
> dentro de los contenedores `.PAK` del juego se meten en ellos, se convierten los archivos FEmulator PAK de los mods
> de PC, y los parches de emulador (`.pchtxt`) pasan a ser archivos `.ips`. Y la música de fondo puede venir de una
> carpeta tuya en MEGA ([cómo](docs/MEGA.es.md)).
>
> **0.0.5: un diseño nuevo, música de fondo, versiones del juego y actualizaciones desde la app.**
> La interfaz es nueva, hecha desde cero pensando en el estilo de Persona 5: el nombre de cada página entra sobre una
> ciudad de noche junto a la fecha de hoy, como el calendario del juego, e instalar un mod es un chat en un móvil
> rojo. Tus propias canciones suenan de fondo mientras exploras, instalas y gestionas mods, en un orden aleatorio
> nuevo cada vez que abres la app (ponlas en `switch/Compendium/music/p5r`; la app no trae música). Se
> reconocen los mods escritos para la versión "1.01" o "1.02" del juego, y se elige la parte del mod para tu
> versión. Compendium puede actualizarse solo desde Settings, sin PC. Y el `PATCH1.CPK` que arma ahora tiene
> exactamente la misma estructura que el que hace la herramienta de CriWare.
>
> **0.0.4: más mods quedan donde el juego los busca.** Todos los mods de Persona 5 Royal para
> Switch de GameBanana pasaron por las reglas de la app, y se arreglaron los que irían a un lugar equivocado:
> carpetas con el nombre de los CPK de la versión de PC (`BASE.CPK`), voces en inglés en `SOUND_E`, y las carpetas
> `BUSTUP` y `CUTIN` del juego. Los parches de exefs (`.ips`) se instalan en la carpeta de Atmosphère, los archivos
> que vienen sin carpeta van donde el juego tiene uno con el mismo nombre, y las partidas guardadas y los mods solo
> para emuladores tienen un mensaje claro en vez de instalarse.
>
> **0.0.3: funcionan los mods hechos para armarse en un PC**, como el que trae la intro de Persona 5 (una carpeta
> `PATCH1` con `cpkmakec` de CriWare), y la copia propia del juego de un archivo ya no tapa la del mod.
>
> **0.0.2: los mods se instalan en la Switch.** El error que detenía cada instalación en la 0.0.1
> está arreglado, y los mods que la 0.0.1 ya descargó se instalan sin volver a descargarse. La versión viene ahora
> en un zip con la carpeta `switch` lista para copiar en la SD, con una guía corta en español e inglés. Y un icono
> nuevo.
>
> **0.0.1, la primera versión:** los mods de Persona 5 Royal de GameBanana (de Switch y de PC) en la consola, el
> `PATCH1.CPK` del juego armado en la Switch, paquetes de Aemulus y otros formatos de mods, orden de carga y
> conflictos, p5rcbt.
>
> Todos los detalles están en el [registro de cambios](CHANGELOG.md) (en inglés).

## Capturas

<p align="center"><sub>Con publicaciones de ejemplo en lugar de las de GameBanana: en la consola, cada mod muestra
sus propias imágenes y su descripción.</sub></p>

<table>
  <tr>
    <td colspan="2"><img src="docs/images/screenshots/home.jpg" alt="El menú principal: Browse, Search, Add mods, My mods y Settings como palabras grandes inclinadas sobre rojo, y sobre negro la fecha, para qué sirve la página elegida y cuántos mods están activos"></td>
  </tr>
  <tr>
    <td colspan="2" align="center"><sub>Nuevo en la 0.0.6: el menú principal del New Design</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/images/screenshots/browse.jpg" alt="La página Explorar: los mods de Persona 5 Royal en GameBanana, con la imagen y los detalles del mod elegido"></td>
    <td width="50%"><img src="docs/images/screenshots/choose-file.jpg" alt="Instalar un mod: un chat en un móvil rojo donde el mod ofrece sus archivos"></td>
  </tr>
  <tr>
    <td align="center"><sub>Explora los mods de Persona 5 Royal en GameBanana, con imágenes y detalles</sub></td>
    <td align="center"><sub>Instalar es un chat en el móvil: el mod ofrece sus archivos y tú eliges uno</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/pc-mods.jpg" alt="La pestaña de mods de PC de la página Explorar"></td>
    <td><img src="docs/images/screenshots/installed.jpg" alt="El móvil después de instalar: el mod dice que está instalado y activado"></td>
  </tr>
  <tr>
    <td align="center"><sub>Mods hechos para la versión de PC, adaptados a la Switch al instalarlos</sub></td>
    <td align="center"><sub>Listo: qué se instaló y dónde se armaron los mods del juego</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/conflict.jpg" alt="Un aviso antes de instalar: el mod cambia archivos que también cambian dos mods instalados"></td>
    <td><img src="docs/images/screenshots/my-mods.jpg" alt="Mis mods: el orden de carga con avisos de conflictos e interruptores"></td>
  </tr>
  <tr>
    <td align="center"><sub>Antes de instalar, te dice cuáles de tus mods cambian los mismos archivos (y cuáles se juntan)</sub></td>
    <td align="center"><sub>Mis mods: orden de carga, conflictos, y activar o desactivar sin borrar nada</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/add-mods.jpg" alt="Agregar mods: archivos en la tarjeta SD, mods de SimpleModManager, un número de mod, un enlace desde el móvil"></td>
    <td><img src="docs/images/screenshots/options.jpg" alt="Elegir qué versiones de un mod instalar"></td>
  </tr>
  <tr>
    <td align="center"><sub>Agrega mods desde la SD, SimpleModManager, un número de mod o tu móvil</sub></td>
    <td align="center"><sub>Mods que vienen en varias versiones: elige las que quieras</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/phone-link.jpg" alt="Un código QR para enviar un enlace de descarga desde el móvil"></td>
    <td><img src="docs/images/screenshots/settings.jpg" alt="Ajustes: la sección de música de fondo, con la canción que acaba de empezar en una franja abajo a la izquierda"></td>
  </tr>
  <tr>
    <td align="center"><sub>¿Encontraste un mod en el móvil? Escanea el código y envía el enlace a la Switch</sub></td>
    <td align="center"><sub>Tus propias canciones de fondo, en un orden nuevo cada vez; en Ajustes está el resto</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/adapted.jpg" alt="My mods: los detalles de un mod dicen que sus archivos también se usan con el juego en español y se metieron en el DATMSG.PAK del juego"></td>
    <td><img src="docs/images/screenshots/mega.jpg" alt="Ajustes: elegir qué carpeta de una carpeta de MEGA suena en la sección de Persona 5 Royal"></td>
  </tr>
  <tr>
    <td align="center"><sub>0.0.6: cada mod dice qué se adaptó (tu idioma, parches, contenedores)</sub></td>
    <td align="center"><sub>0.0.6: canciones desde una carpeta tuya en MEGA, elegida para cada sección</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/your-language.jpg" alt="My mods: los detalles de un mod en inglés dicen que sus diálogos, nombres y sprites son los del propio juego en español donde no los cambió, y que comparte archivos con otro mod que se juntan"></td>
    <td><img src="docs/images/screenshots/merged.jpg" alt="My mods: dos mods que cambian el mismo archivo de texto, juntos en lugar de que uno reemplace al otro"></td>
  </tr>
  <tr>
    <td align="center"><sub>Nuevo en la 0.0.6: lo que un mod en inglés no cambió sigue en tu idioma</sub></td>
    <td align="center"><sub>Nuevo en la 0.0.6: dos mods que cambian el mismo texto funcionan juntos</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/search.jpg" alt="La página Search: cómo buscar, y las últimas búsquedas para repetirlas"></td>
    <td><img src="docs/images/screenshots/notes.jpg" alt="Mis mods: los avisos de un mod en tarjetas oscuras, con su lugar en el orden de carga, su tipo y sus archivos en etiquetas"></td>
  </tr>
  <tr>
    <td align="center"><sub>Nuevo en la 0.0.6: Search muestra cómo buscar y tus últimas búsquedas</sub></td>
    <td align="center"><sub>Nuevo en la 0.0.6: los avisos de cada mod se leen mejor</sub></td>
  </tr>
  <tr>
    <td><img src="docs/images/screenshots/designs.jpg" alt="Settings pregunta qué diseño debe tener el menú: New Design, Classic Design"></td>
    <td><img src="docs/images/screenshots/classic.jpg" alt="Browse con el diseño clásico"></td>
  </tr>
  <tr>
    <td align="center"><sub>Nuevo en la 0.0.6: elige el diseño del menú en Settings, cuando quieras</sub></td>
    <td align="center"><sub>El diseño clásico (Classic Design): el menú como era antes del rediseño</sub></td>
  </tr>
</table>

<sub>La interfaz de la app está en inglés por ahora.</sub>

## Características

- **Arma el CPK en la consola.** Persona 5 Royal lee sus archivos desde archivos `.CPK`, así que sus mods tienen
  que ir dentro de uno. Compendium lo hace en la Switch: tus mods van al `PATCH1.CPK` del juego, junto con los
  archivos PATCH1 del propio juego, cada vez que agregas, quitas o desactivas uno.
- **GameBanana integrado.** Explora y busca los mods de Persona 5 Royal con sus imágenes, descripciones y
  archivos, e instala uno con **A**. El archivo que corresponde a tu versión del juego aparece destacado.
- **Mods de PC adaptados.** Los mods hechos para la versión de PC con Reloaded-II (P5R Essentials) se
  convierten en mods de Switch al instalarlos: sus archivos del juego van al CPK, sus archivos FEmulator PAK van
  dentro de los contenedores del juego, y sus texturas y sprites de FEmulator SPD a las hojas de sprites del juego.
- **Mods en tu idioma.** La mayoría de los mods solo traen archivos en inglés, que el juego no lee en otro idioma.
  Compendium también los pone donde el juego busca en el tuyo (español, francés, italiano o alemán; el de la consola,
  o el que elijas en Ajustes), así que también funcionan ahí, y todo lo que no cambiaron (diálogos, nombres, tablas,
  sprites) es lo del propio juego en tu idioma: solo lo que escribió el mod se ve en inglés.
- **Lo que Aemulus combina en un PC, combinado en la Switch:** los parches de tablas (`.tbp`, `.tblpatch`) y los
  binarios (`.bp`) se aplican a las tablas y archivos del propio juego, los archivos que van dentro de los
  contenedores `.PAK`/`.BIN` del juego se meten en ellos, y cuando dos mods cambian el mismo texto (`.bmd`), el mismo
  script (`.bf`, si solo uno cambió su código), la misma hoja de sprites (`.spd`) o el mismo contenedor, sus cambios
  se juntan para que funcionen los dos.
- **Los parches de emulador funcionan en una Switch.** El `.pchtxt` de un mod (para Yuzu o Ryujinx) pasa a ser un
  `.ips` para Atmosphère, y se avisa de los parches del programa hechos para otra versión del juego.
- **Muchos formatos de mods:** paquetes de Aemulus (el formato habitual de los mods de Switch), archivos
  `PATCH1.CPK` ya hechos, carpetas de Atmosphère y de SimpleModManager, carpetas de p5rcbt y archivos sueltos
  del juego ([detalles](#qué-mods-funcionan)).
- **Varios mods a la vez, con orden de carga.** Cuando dos mods cambian el mismo archivo, gana el que está más
  arriba en Mis mods (salvo que sus cambios se puedan juntar), y la app te dice qué archivos chocan, y cuáles se
  juntan, antes de instalar.
- **Activar y desactivar sin borrar.** Se guarda una copia de cada mod, así que desactivar uno solo vuelve a
  armar el CPK sin él. Mantén **L** al abrir el juego para jugar una vez sin ningún mod.
- **Mods desde cualquier lado:** GameBanana, el número de un mod, proyectos de GitHub (su última versión), un
  enlace enviado desde tu móvil con un código QR, o archivos que copies en `switch/Compendium/inbox`.
- **Trae lo que ya tienes:** los mods guardados para **SimpleModManager** (`sd:/mods/…`) y un `PATCH1.CPK` que
  hayas copiado a mano.
- **Compatible con p5rcbt.** Instala el plugin de Skyline p5rcbt desde Ajustes y cambia sus opciones (60 FPS,
  el menú de ajustes de la versión de PC).
- **Cuida tu tarjeta SD.** Los archivos que ya estaban donde escribe la app se guardan aparte y vuelven a su
  lugar cuando desactivas tus mods, y la app explica el cierre de Atmosphère al cargar mods (Program ID
  010041544D530000) si ocurre.
- **Conoce las versiones del juego.** Reconoce los mods escritos para "1.01", "1.02" o "v1.0.2", elige la parte del
  mod hecha para tu versión, y no mezcla los archivos propios del juego leídos antes de una actualización con los
  nuevos.
- **Se actualiza sola.** Settings → Update Compendium descarga la versión nueva desde GitHub, la comprueba y la abre.
- **Un diseño propio**, inspirado en Persona 5: un menú principal de palabras grandes inclinadas sobre rojo y negro,
  letras recortadas, listas en diagonal, la fila elegida como un papel rasgado que salta, la fecha de hoy como el
  calendario del juego, y franjas que cruzan la pantalla al cambiar de página. Las instalaciones y preguntas son un
  chat. Search recuerda tus últimas búsquedas.
- **Dos diseños del menú.** **Settings → Menu design** cambia al instante entre New Design (el nuevo) y Classic Design
  (el menú de antes: una ciudad de noche, pestañas y un teléfono rojo), con las mismas páginas y funciones en los dos. La app lo recuerda para cada juego.
- **Música de fondo: tus canciones.** Pon archivos MP3, OGG, FLAC o WAV en `switch/Compendium/music/p5r` y suenan
  mientras usas la app, en un orden aleatorio nuevo cada vez que la abres, una entrando sobre la otra. En Settings
  cambias el volumen, pasas de canción o la desactivas. La app no trae música.
- **Canciones desde MEGA.** Conecta el enlace de una carpeta de MEGA y elige una de sus carpetas para cada sección
  (Compendium NX, Persona 5 Royal y los Persona que vendrán): sus canciones se bajan a la tarjeta SD y también suenan.
  Solo de lectura, sin iniciar sesión ni contraseña, con el enlace guardado cifrado en la consola
  ([detalles](docs/MEGA.es.md)).
- **Un registro para reportar errores** (`switch/Compendium/log.txt`): qué se instaló y armó, dónde quedaron los
  archivos de cada mod, y cualquier error.

## Qué necesitas

| | Qué |
|---|---|
| **Consola** | Una Nintendo Switch, Switch OLED o Switch Lite con [Atmosphère](https://github.com/Atmosphere-NX/Atmosphere) y el Homebrew Menu. Usa emuMMC y guarda una copia de tu tarjeta SD y tus partidas. |
| **Juego** | Tu propio *Persona 5 Royal* para Switch (ID de título `01005CA01580E000`). Cualquier versión funciona con el modo predeterminado; el plugin p5rcbt necesita la versión **1.0.2**. |
| **Internet** | Wi-Fi, para explorar y descargar mods. Sin él, copia los archivos de los mods en `switch/Compendium/inbox`. |
| **Tarjeta SD** | Espacio para tus mods dos veces: la app guarda una copia de cada uno y arma el CPK a partir de ellas. |
| **PC** | No hace falta. |

## Cómo instalar

> [!TIP]
> **¿Nuevo en el homebrew de Switch?** Primero prepara tu consola con firmware personalizado (Atmosphère) y el
> Homebrew Menu: la guía de la comunidad [switch.hacks.guide](https://switch.hacks.guide/) lo explica paso a
> paso. ¿No sabes qué son emuMMC, LayeredFS o un CPK? Mira el [glosario](docs/INSTALL.es.md#glosario).

<img src="docs/images/install-steps.es.png" alt="Instalar en 4 pasos: descarga el zip, copia su carpeta switch a la SD, abre Compendium con R + cualquier juego, pulsa A en un mod y abre Persona 5 Royal" width="100%">

1. **Descarga.** En la página de [Releases](../../releases), en **Assets**, descarga **`Compendium-<versión>.zip`**
   (no "Source code", que es solo para desarrolladores).
2. **Copia a la tarjeta SD.** Descomprímelo y copia su carpeta **`switch`** en la raíz de tu tarjeta SD. Se une a
   la carpeta `switch` que ya está, y la app queda en `switch/Compendium/`. En un Mac, copia solo la carpeta
   `Compendium` dentro de la carpeta `switch` de tu SD (Finder reemplaza las carpetas en vez de unirlas).
3. **Abre.** Mantén **R** mientras abres cualquier juego para que aparezca el Homebrew Menu y elige
   **Compendium**.
4. **Elige mods.** En **Browse** (Explorar), pulsa **A** en un mod y luego **A** en su archivo. Pulsa **+** para
   cerrar la app y abre Persona 5 Royal: tus mods ya están.

> [!WARNING]
> Abre el Homebrew Menu con **R + un juego** (title takeover) siempre que puedas. Desde el Álbum, el homebrew
> recibe mucha menos memoria: Compendium funciona ahí, pero con mods grandes se le puede acabar.

### Paso único: los archivos del propio juego (recomendado)

`PATCH1.CPK` viene con la actualización del juego y tiene algunos de sus archivos. Para que la app los conserve
al armar el de tus mods, deja que los lea una vez (y otra vez después de cada actualización del juego):

1. Pulsa **+** para cerrar la app.
2. Mantén **L y R** y abre Persona 5 Royal. Sigue manteniendo hasta que aparezca el Homebrew Menu.
   (R abre el Homebrew Menu en lugar del juego; L desactiva los mods en ese inicio.)
3. Abre Compendium. Lee los archivos solo y te avisa cuando termina.

También lee la lista de archivos del juego, que usa para ubicar los archivos de los mods que no traen su carpeta
del CPK y para encontrar los contenedores donde van los archivos de los mods, y guarda los archivos del propio juego
que los mods cambian por partes: tablas (los parches de tablas de Aemulus), contenedores (archivos que van dentro de
un `.PAK`), y los textos, nombres y hojas de sprites que trae un mod en inglés, en inglés y en tu idioma, para
conservar tu idioma donde el mod no los cambió. Los mods que necesitan uno que todavía no tiene lo dicen en sus
detalles, y se terminan la próxima vez que abras la app de esta forma.

<details>
<summary><b>Cómo queda la tarjeta SD</b></summary>

```
sd:/
├── switch/Compendium/
│   ├── Compendium.nro       la app
│   ├── README.txt           una guía corta, en español e inglés
│   ├── LICENSES.txt         la licencia de Compendium y los componentes de código abierto que usa
│   ├── library/             una copia de cada mod instalado
│   ├── inbox/               pon archivos aquí para instalarlos desde Add mods
│   ├── music/p5r/           tus canciones para la música de fondo (la app no trae ninguna)
│   ├── music/mega/          las canciones bajadas de tu carpeta de MEGA, si conectas una
│   ├── original/            el PATCH1.CPK y la lista de archivos del juego, y las tablas, contenedores y textos que necesitan los mods
│   ├── mega.json            el enlace de tu carpeta de MEGA (cifrado) y las carpetas elegidas; secret.bin: la sal de su clave
│   ├── backup/              tus propios archivos que la app guardó aparte (vuelven cuando los mods están desactivados)
│   ├── settings.json        los ajustes de la app
│   ├── state.json           qué está instalado y armado
│   └── log.txt              qué hizo la app y cualquier error: adjúntalo a los reportes de errores
├── atmosphere/contents/01005CA01580E000/
│   └── romfs/CPK/PATCH1.CPK el CPK armado con tus mods (modo predeterminado)
└── p5r/bind/Compendium.cpk  el CPK armado con tus mods (modo p5rcbt)
```

</details>

La [guía de instalación completa](docs/INSTALL.es.md) explica cómo actualizar, hacer copias, conseguir mods sin
Wi-Fi y la [solución de problemas](docs/INSTALL.es.md#solución-de-problemas).

### Actualizar

Desde la 0.0.5: **Settings → Update Compendium**. La app descarga la versión nueva desde GitHub, la comprueba con
la publicación, se reemplaza y vuelve a abrirse (también te avisa cuando sale una nueva). O copia la carpeta
`switch` del zip nuevo sobre la anterior, como antes. Tus mods, el orden de carga y los ajustes se conservan de
las dos formas.

## Uso

La app está en inglés; entre paréntesis, qué significa cada página.

En el menú principal, **arriba / abajo** y **A** abren una página, y con **B** vuelves a él (el Classic Design no tiene
menú principal). **ZL / ZR** cambian de página; las páginas están arriba (también puedes tocarlas).

| Página | Qué hace | Botones |
|---|---|---|
| **Browse** (Explorar) | Los mods de Persona 5 Royal en GameBanana | **L / R** mods de Switch o de PC · **Y** ordenar · **X** buscar · **A** instalar |
| **Search** (Buscar) | Busca por nombre o autor, o escribe el número de un mod (el final de su enlace de GameBanana) | **X** buscar · **A** abrir |
| **Add mods** (Agregar mods) | Archivos en `switch/Compendium/inbox`, los mods de SimpleModManager, un `PATCH1.CPK` copiado a mano, un enlace desde tu móvil, un número de mod | **A** instalar · **X** borrar el archivo |
| **My mods** (Mis mods) | Tu orden de carga: gana el mod de más arriba | **A** activar/desactivar · **L / R** subir/bajar · **X** quitar |
| **Settings** (Ajustes) | Actualizaciones, música (y MEGA), cómo llegan los mods al juego, el idioma del juego, los archivos del propio juego, p5rcbt, complementos en segundo plano, almacenamiento | **A** cambiar · **◀ ▶** volumen |

**+** cierra la app desde cualquier página, y **B** vuelve atrás.

## Qué mods funcionan

| Cómo viene el mod | Qué hace la app |
|---|---|
| **Paquete de Aemulus** (una carpeta con `Package.xml`), el formato habitual de los mods de P5R para Switch | Sus archivos van al CPK en las rutas que tienen, como hace Aemulus; se aplican sus parches de tablas y binarios (abajo) |
| **Un `PATCH1.CPK` ya hecho** o cualquier `.cpk` de un mod | Sus archivos se usan tal cual, combinados con tus otros mods |
| **Carpetas de Atmosphère o de SimpleModManager** (`atmosphere/contents/01005CA01580E000/…`) | El CPK de dentro se combina; los trucos, parches de exefs y plugins van a la tarjeta SD |
| **Archivos sueltos del juego** (`BASE/…`, `EN/…`, `PATCH1/…`, `romfs/CPK/PATCH1/…` de Aemulus, `PATCH1.CPK_unpacked` de CriPakTools) | Se empaquetan en el CPK |
| **Carpetas de p5rcbt** (`p5r/bind/…`) | Se empaquetan en el CPK |
| **Mods de PC para Reloaded-II** (`ModConfig.json`, `P5REssentials/CPK/…`, `FEmulator/PAK/…`, `FEmulator/SPD/…`) | Se adaptan: sus archivos del juego se empaquetan en el CPK, los archivos FEmulator PAK van dentro de los contenedores del juego, y las texturas y sprites de FEmulator SPD a las hojas de sprites del juego. La mayoría de los archivos de los mods de PC también funcionan en Switch, pero no todos |
| **Parches de emulador** (`.pchtxt`) y parches de exefs (`<build id>.ips`) | Se convierten en (o se copian como) archivos `.ips` para Atmosphère; solo funcionan en la versión del juego para la que se hicieron |

### Se adaptan mientras se arma el CPK

Cada vez que arma tus mods, Compendium adapta lo que haga falta, sin cambiar los archivos de los mods, y escribe en
los detalles de cada mod (**My mods**) qué hizo:

- **El idioma del juego.** El juego lee un archivo de la carpeta de su idioma (`ES/`, `FR/`, `IT/`, `DE/`) antes que
  de `BASE/`, así que un mod que solo trae `EN/` no aparecía con el juego en otro idioma. Sus archivos también se
  ponen en la carpeta de tu idioma. Tu idioma es el de la consola (el juego lo sigue); cámbialo en **Settings →
  Game language**, o desactiva las copias con **Use mods made for other languages**.
- **El texto de tu idioma, donde el mod no lo cambió** (nuevo en la 0.0.6). En esas copias, todo lo que el mod dejó
  como lo tiene el juego en inglés se toma del archivo del propio juego en tu idioma, pieza por pieza: diálogos y
  opciones de los `.bmd` y de los textos dentro de los scripts `.bf` (también los nombres de quien habla), nombres de
  `NAME.TBL`, registros de las tablas `.ftd`/`.ctd`/`.ttd` y texturas de las hojas de sprites `.spd` (cada una con sus
  sprites). Los cambios del propio mod quedan como los hizo, en el orden en que los puso, así sus scripts siguen
  encontrando cada línea. Un texto escrito para francés, italiano, alemán o español que termina en el juego en inglés
  pierde sus tildes, que la fuente inglesa no tiene. Una fuente hecha para inglés solo se usa en tu idioma si las
  fuentes del propio juego para los dos son iguales.
- **Archivos que traen varios mods, juntos** (nuevo en la 0.0.6). Dos o más mods que cambian el mismo `.bmd` se
  combinan diálogo por diálogo sobre el del propio juego, como hace la combinación de BMD de Aemulus, y el mismo `.spd`
  textura por textura y sprite por sprite; también dentro de los contenedores. Solo donde dos mods cambian el mismo
  diálogo o la misma textura gana el de más arriba.
- **Texturas y sprites sueltos para una hoja de sprites** (nuevo en la 0.0.6): los `<nombre>[<id>].dds` y
  `<id>.spdspr` de Aemulus en una carpeta con el nombre del `.spd`, y los `tex_<id>.dds`, `spr_<ids>.dds` y
  `spr_<id>.spdspr` del emulador de SPD de PC, se meten en la hoja de sprites del juego.
- **Los parches de tablas de Aemulus** (`tblpatches/*.tbp`, `*.tblpatch`): se aplican a las tablas del propio juego
  (habilidades, Personas, objetos, nombres…), o a una tabla que traiga otro mod. Varios mods pueden cambiar la misma
  tabla.
- **Los parches binarios de Aemulus** (`binarypatches/*.bp`): bytes que se escriben en un archivo del juego.
- **Archivos que van dentro de los contenedores del juego** (`EN/INIT/DATMSG/datItemHelp.bmd` va dentro de
  `EN/INIT/DATMSG.PAK`): se meten en ellos. Cuando dos o más mods traen el mismo contenedor entero, se juntan los
  archivos que cambió cada uno, así funcionan todos. Un contenedor hecho para inglés solo lleva al de tu idioma los
  archivos que cambió, así el resto sigue en tu idioma.

Los parches, los contenedores, el texto de tu idioma y los archivos juntados necesitan los archivos del propio juego,
que la app lee en el [paso único](#paso-único-los-archivos-del-propio-juego-recomendado) (y guarda): hasta entonces,
esos mods se usan como vienen (en inglés), esperan para el resto, y lo dicen.

**Lo que no se puede adaptar** (la app lo avisa al instalar, y el resto del mod sí se instala):

- **Lo que escribió un mod no se traduce**: las líneas, nombres e imágenes que cambió siguen en su idioma
  (traducirlos necesitaría un traductor, no un gestor de mods). Las palabras dibujadas en imágenes (texturas `.dds`)
  quedan como las dibujó el mod.
- Los scripts `.flow` de Aemulus (y los textos `.msg` que incluyen): compilarlos necesita todo el compilador y
  descompilador de FlowScript de Atlus Script Tools (unas 28.000 líneas de C#) y la biblioteca de funciones del juego,
  un programa de PC. Ningún mod de Persona 5 Royal para Switch en GameBanana los usa. FEmulator BF y BMD de
  Reloaded-II (`.flow`, `.msg`) quedan fuera por lo mismo.
- Los parches de sprites de Aemulus (`spdpatches/*.spdp`): Aemulus se los pasa a otro programa de PC, cerrado (SPD
  Patcher), cuyas reglas no están publicadas. Las hojas de sprites en sí, y las texturas y sprites sueltos, sí se
  manejan (arriba).
- La combinación de sonidos de Aemulus (`.adx`/`.hca` sueltos en una carpeta con el nombre de un `.acb`/`.awb`):
  reescribe las tablas de sonido de CRI con herramientas de PC; los `.acb`/`.awb` completos se usan como vienen.
  FEmulator AWB (los sonidos de la versión de PC) está cifrado de otra forma que los de Switch.
- Los mods de código de PC (`.dll`), que no pueden funcionar en la Switch.
- Los parches del programa (`.ips`, `.pchtxt`) para otra versión del juego que la tuya: el código que cambian se movió
  con la actualización, así que Atmosphère solo los aplica en la versión para la que se hicieron. My mods avisa cuando
  es así.

### Cómo llegan los mods al juego

Elige en **Settings → Load mods with**:

- **PATCH1.CPK (sin plugin)**, el predeterminado. La app arma `atmosphere/contents/01005CA01580E000/romfs/CPK/PATCH1.CPK`
  con tus mods y los archivos PATCH1 del propio juego, y el LayeredFS de Atmosphère lo carga. Funciona con
  cualquier versión del juego.
- **p5rcbt (plugin de Skyline).** La app arma `p5r/bind/Compendium.cpk`, que [p5rcbt](https://github.com/Raytwo/p5rcbt)
  agrega a los archivos del juego. El PATCH1.CPK del juego no se toca. p5rcbt solo funciona con la versión
  **1.0.2** del juego; instálalo desde Ajustes.

## Estado

> [!NOTE]
> **En pruebas.** La app explora GameBanana e instala mods en una Switch; los próximos reportes dirán cómo funcionan
> los mods en el juego. El núcleo de la app (el armado del CPK, los
> formatos de mods, el orden de carga) se comprueba con pruebas automáticas en cada cambio. Haz copia de tus
> partidas y usa emuMMC.

| Parte | Estado |
|---|---|
| Abrir la app, explorar y buscar en GameBanana | ✅ Funciona en una Switch |
| Descargar e instalar mods | ✅ Funciona en una Switch desde la 0.0.2 |
| Armado de PATCH1.CPK (modo predeterminado) | 🧪 Comprobado con pruebas; esperando reportes de mods que aparezcan en el juego |
| Paquetes de Aemulus, CPKs, carpetas de Atmosphère / SimpleModManager / p5rcbt, archivos sueltos | 🧪 Comprobado con pruebas; esperando reportes |
| Mods de PC (Reloaded-II) | 🧪 Se adaptan los archivos del juego; ❌ los mods de código `.dll` no pueden funcionar en la Switch |
| Modo p5rcbt y sus ajustes | 🧪 Solo la versión 1.0.2 del juego |
| Mods hechos para inglés, con el juego en español, francés, italiano o alemán | 🧪 Desde la 0.0.6: comprobado con pruebas y en un ordenador; esperando reportes |
| Textos, nombres, tablas y sprites de tu idioma donde un mod en inglés no los cambió | 🧪 Nuevo en la 0.0.6: comprobado con pruebas y en un ordenador con archivos como los del juego; esperando reportes |
| Textos (`.bmd`) y hojas de sprites (`.spd`) que cambian varios mods, juntos; texturas y sprites sueltos (Aemulus, FEmulator SPD) | 🧪 Nuevo en la 0.0.6: comprobado con pruebas y en un ordenador; esperando reportes |
| Parches de tablas y binarios de Aemulus, archivos que van dentro de los `.PAK`/`.BIN` del juego, contenedores que traen varios mods | 🧪 Desde la 0.0.6: comprobado con pruebas y en un ordenador; esperando reportes |
| Archivos FEmulator PAK de los mods de PC, parches de emulador (`.pchtxt`) | 🧪 Desde la 0.0.6 |
| `.flow` y parches de sprites (`.spdp`) de Aemulus; FEmulator BF, BMD, AWB | ❌ No es posible en la consola (arriba): el resto de esos mods se instala |
| Canciones desde MEGA | 🧪 Nuevo en la 0.0.6: comprobado contra el cifrado de MEGA con pruebas y en un ordenador; esperando reportes |
| La interfaz nueva | ✅ Desde la 0.0.5 |
| Versiones 1.0.0, 1.0.1 y 1.0.2 del juego (mods que las nombran, archivos propios del juego por versión) | ✅ Desde la 0.0.5 (p5rcbt: solo 1.0.2) |
| Actualizar la app desde Settings | ✅ Desde la 0.0.5 (para las versiones posteriores a la 0.0.5) |
| Música de fondo (tus propias canciones, en orden aleatorio en cada visita) | 🧪 Nueva en la 0.0.5: comprobada en un ordenador, a la espera de reportes desde una Switch |
| Persona 4 Golden, Persona 3 Portable, Persona 4 Arena Ultimax, Persona 3 Reload (Switch 2), Persona 5 Strikers, Persona 5 Tactica | 🔜 Previstos para versiones futuras |

**Problemas conocidos**
- **El mod de la intro de Persona 5** no aparecía con el juego en español (ni en ningún idioma que no fuera inglés)
  hasta la 0.0.5: su video solo está en `EN/MOVIE/`, y el juego lee `ES/MOVIE/`. La 0.0.6 también lo pone en la
  carpeta de tu idioma. Si sigue sin aparecer, envía `switch/Compendium/log.txt`, tu versión del juego y el idioma de
  la consola.
- La 0.0.1 no puede instalar mods en una Switch, la 0.0.2 no aplica los mods hechos para armarse con `cpkmakec`, y
  la 0.0.3 pone los archivos de algunos paquetes en la carpeta equivocada: usa la versión más reciente.
- Los mods con parches de tablas instalados con la 0.0.5 o antes no los guardaron: sus detalles lo dicen; vuelve a
  instalarlos.
- Los cambios de texto que necesitan el compilador de scripts de Atlus (`.flow`, `.msg`) todavía no aparecen.
- El texto en tu idioma de un mod en inglés necesita los archivos del propio juego: hasta que la app los lea (el paso
  único), esos mods muestran sus textos en inglés, como antes.

Mira el [registro de cambios](CHANGELOG.md) para saber qué cambió en cada versión.

## Se buscan testers

Lo que más ayuda ahora son reportes desde consolas reales, en español o en inglés, con el `log.txt` de
`switch/Compendium/`:

| Qué | Cómo ayudar |
|---|---|
| 🎮 **¿Aparece un mod en el juego?** | Instala un mod pequeño (uno de interfaz o de texturas es lo más fácil de ver), abre Persona 5 Royal y fíjate. ¿Apareció? |
| 📦 **Los archivos del propio juego** | Haz el [paso único](#paso-único-los-archivos-del-propio-juego-recomendado) (L + R al abrir el juego). ¿La app dijo que leyó el PATCH1.CPK? |
| 🖥️ **Mods de PC** | Instala un mod de la pestaña **PC mods**. ¿Funciona en el juego? ¿Cuál era? |
| 🧩 **Formatos de mods** | Un mod que la app no pudo leer, o que se instaló pero no funcionó: envía el enlace a su página. |
| 🔌 **p5rcbt** (versión 1.0.2 del juego) | Instala p5rcbt desde Ajustes y cambia **Load mods with** a p5rcbt. ¿Funcionan tus mods y la opción de 60 FPS? |
| 🌍 **Tu idioma** | Con la consola en español, francés, italiano o alemán: ¿un mod de texto hecho para inglés muestra tu idioma donde no cambió nada, y sus propias líneas donde sí? |
| 📊 **Parches de tablas** | Un mod con `tblpatches` (multiplicadores de EXP, nombres nuevos de habilidades o Personas): ¿se ve el cambio? |
| ☁️ **MEGA** | Conecta una carpeta de MEGA para la música: ¿se bajaron las canciones y sonaron? |
| 📱 **Enlace desde el móvil** | Envía el enlace de un mod desde tu móvil con el código QR. ¿Llegó? |

Abre un [issue](../../issues/new/choose): el formulario pide todo lo necesario.

## Preguntas frecuentes

<details>
<summary><b>¿Necesito un PC?</b></summary>

No. Compendium busca, descarga, descomprime e instala los mods en la Switch, y también arma ahí el CPK del juego.
Un PC (o un móvil) solo sirve para buscar mods en una pantalla más grande: envía el enlace a la Switch con el
código QR de la página **Add mods**.
</details>

<details>
<summary><b>¿Trae la música de Persona 5?</b></summary>

No. La música es de ATLUS, así que no se puede compartir con la app, igual que los archivos del juego. Compendium
reproduce las canciones que pongas en `switch/Compendium/music/p5r` en la tarjeta SD (MP3, OGG, FLAC o WAV), o en una
carpeta tuya de MEGA ([cómo](docs/MEGA.es.md)), en un orden aleatorio nuevo cada vez que lo abres. Las canciones con
etiquetas muestran su título y artista al empezar; las demás, el nombre del archivo.
</details>

<details>
<summary><b>¿Es seguro conectar mi MEGA?</b></summary>

Compendium nunca te pide el correo ni la contraseña de MEGA y nunca inicia sesión: usa un enlace de carpeta, que solo
abre esa carpeta, en modo lectura. Nunca sube, cambia ni borra nada ahí. El enlace se guarda en la consola, cifrado
con una clave ligada a ella, nunca se escribe en el registro, y se borra al desconectar. Cualquiera que tenga el
enlace puede leer la carpeta, así que no lo compartas. [Más sobre privacidad](docs/MEGA.es.md#privacidad-y-seguridad).
</details>

<details>
<summary><b>Un mod funciona en inglés pero no con el juego en español (o francés…). ¿Por qué?</b></summary>

Persona 5 Royal lee primero un archivo de la carpeta de su idioma (`ES/…`), y la mayoría de los mods solo traen el
inglés (`EN/…`). Desde la 0.0.6, Compendium también pone los archivos del mod en la carpeta de tu idioma, así que el
mod funciona, y todo lo que el mod no cambió en ellos (diálogos, nombres, tablas, sprites) es lo del
propio juego en tu idioma. Solo lo que escribió el propio mod se ve en inglés. El idioma es el de la consola;
**Settings → Game language** lo cambia.
</details>

<details>
<summary><b>¿Por qué tiene que armar un CPK? ¿No basta con copiar la carpeta del mod?</b></summary>

Persona 5 Royal guarda sus archivos dentro de grandes archivos `.CPK`. El LayeredFS de Atmosphère puede
reemplazar archivos completos de un juego, pero no archivos sueltos dentro de otro archivo, así que los mods de
P5R para Switch vienen como un `PATCH1.CPK` con sus archivos dentro. Pero solo hay un `PATCH1.CPK`, así que dos
mods que traen el suyo se pisarían.

Compendium resuelve las dos cosas: toma los archivos de cada mod activado, en tu orden de carga, agrega los
archivos PATCH1 del propio juego y escribe un solo `PATCH1.CPK` con todos. En un PC, eso es lo que hacen Aemulus
o CriPakTools.
</details>

<details>
<summary><b>¿Puedo usar varios mods al mismo tiempo?</b></summary>

Sí. Todos los mods activados van al mismo CPK. Si dos cambian el mismo texto (`.bmd`), la misma hoja de sprites
(`.spd`) o el mismo contenedor, sus cambios se juntan, así funcionan los dos. Los demás archivos solo pueden venir de
un mod: el que está más arriba en **My mods**. La app te avisa antes de instalar, y My mods marca los mods que chocan.
Sube un mod con **L** para que gane.
</details>

<details>
<summary><b>¿Es Aemulus o Reloaded-II para Switch?</b></summary>

No exactamente. Hace en la Switch lo que Aemulus hace en un PC con los mods de P5R para Switch: pone los
archivos de los mods en un CPK, en un orden de carga, aplica sus parches de tablas y binarios, mete archivos en los
contenedores del juego, combina los textos (`.bmd`) y hojas de sprites (`.spd`) que cambian varios mods, y mete las
texturas y sprites sueltos en las hojas de sprites del juego. Los scripts de Aemulus (`.flow`) necesitan el
compilador de scripts de Atlus, que funciona en un PC, así que no están (ningún mod de Switch en GameBanana los usa).
Los mods de Reloaded-II para la versión de PC se adaptan: se usan sus archivos del juego, sus archivos FEmulator PAK y
sus texturas de FEmulator SPD; los mods de código (`.dll`) no pueden funcionar en la Switch.
</details>

<details>
<summary><b>Ya tengo mods instalados a mano o con SimpleModManager. ¿Qué pasa con ellos?</b></summary>

No se pierde nada. En **Add mods**, la app muestra los mods de SimpleModManager (`sd:/mods/…`) y un
`PATCH1.CPK` que hayas copiado a mano, y puede agregarlos a la lista para combinarlos con tus otros mods. Los
archivos que ya estaban donde escribe la app se mueven a `switch/Compendium/backup/` y vuelven a su lugar
cuando desactivas tus mods.
</details>

<details>
<summary><b>¿Qué versión del juego necesito?</b></summary>

Cualquiera, con el modo predeterminado (PATCH1.CPK). El plugin p5rcbt solo funciona con la versión 1.0.2.
Algunos mods están hechos para una versión concreta: en la página Browse, el archivo que corresponde a la tuya
aparece marcado con **Matches your game**.
</details>

<details>
<summary><b>Un mod no aparece, o el juego se cierra. ¿Qué hago?</b></summary>

Mira la [solución de problemas](docs/INSTALL.es.md#solución-de-problemas). En resumen: comprueba que el mod esté
activado y por encima de los mods que cambian los mismos archivos, desactiva uno a uno los últimos mods que
agregaste, y mantén **L** al abrir el juego para comprobar que funciona sin mods. Si el juego muestra un error
de Atmosphère con Program ID `010041544D530000`, desactiva los complementos en segundo plano en Ajustes. Luego,
por favor, [abre un issue](../../issues/new/choose) con el `log.txt`.
</details>

<details>
<summary><b>¿Y los otros juegos de Persona?</b></summary>

Están previstos. La app está hecha alrededor de una lista de juegos, y Persona 5 Royal es el primero; Persona 4
Golden, Persona 3 Portable y los demás de Switch vendrán después, cada uno cuando su formato de mods esté listo y
probado.
</details>

<details>
<summary><b>¿Me pueden banear la consola?</b></summary>

Los mods solo cambian los archivos del juego en tu tarjeta SD, pero conectarse a internet con firmware
personalizado puede hacer que una consola sea baneada de los servicios de Nintendo. Usa los mods en un emuMMC y
bloquea los servidores de Nintendo (por ejemplo con la redirección de DNS de Atmosphère o 90DNS). Esa decisión
es tuya.
</details>

<details>
<summary><b>¿Por qué "Compendium"?</b></summary>

En los juegos de Persona, el Compendio es donde se guardan tus Personas, listas para volver a invocarlas. Aquí
guarda tus mods: cada uno que instalas se queda en la biblioteca, listo para volver a activarlo.
</details>

## Cómo funciona

1. **Busca y descarga los mods** con la API de GameBanana, las versiones publicadas en GitHub o un enlace desde
   tu móvil.
2. **Mira dentro de cada archivo** y reconoce qué es el mod (un paquete de Aemulus, un CPK, una carpeta de
   Atmosphère, un mod de PC…) y cuáles de sus versiones sirven para tu juego.
3. **Guarda una copia** del mod en su biblioteca, con las rutas del CPK de sus archivos y sus parches.
4. **Adapta** lo que haga falta: copias para el idioma del juego (con los textos, nombres y sprites del propio juego
   donde el mod no los cambió), parches de tablas y binarios aplicados a los archivos del propio juego, archivos
   metidos dentro de los contenedores del juego, y el mismo texto u hoja de sprites de varios mods juntos.
5. **Arma un solo CPK** con los archivos de cada mod activado (gana el que está más arriba en la lista) y los
   archivos PATCH1 del propio juego, con un lector y escritor de CPK hecho para la app a partir del formato de
   CRI (nombres de archivo, alineación de 2 KB, descompresión CRILAYLA).
6. **El LayeredFS de Atmosphère** le da al juego ese CPK en lugar de su propio `PATCH1.CPK` (o p5rcbt lo carga).

Más en [docs/TECHNICAL.md](docs/TECHNICAL.md) (en inglés): el formato CPK, cómo se reconocen los formatos de
mods, la adaptación, la biblioteca, las carpetas de MEGA y la organización del código.

## Compilar desde el código fuente

Necesitas [devkitPro](https://devkitpro.org/wiki/Getting_Started) con `switch-dev` y `switch-portlibs`, y CMake.
Luego:

```sh
git clone --recursive https://github.com/SantiBros/Compendium-NX
cd Compendium-NX
cmake -S . -B build-switch -DPLATFORM_SWITCH=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-switch --target Compendium.nro
```

El resultado es `build-switch/Compendium.nro`. [docs/BUILDING.md](docs/BUILDING.md) (en inglés) tiene los
detalles, las pruebas, la versión de prueba para PC y cómo se publica una versión.

## Más de SantiBros

Otros proyectos homebrew gratuitos para Nintendo Switch del mismo autor:

- 🏎️ **[NFS Most Wanted 2012 (Android)](https://github.com/SantiBros/NFSMostWanted2012-Android-Switch/blob/main/README.es.md)**: las carreras en Fairhaven, con ajustes en el juego, logros y estados guardados
- 🕷️ **[Spider-Man 2 (Xbox, 2004)](https://github.com/SantiBros/SpiderMan2-2004-NX/blob/main/README.es.md)**: balancéate por Nueva York en modo Original o Remaster, con modo foto y logros
- 🎸 **[Pepperland NX: The Beatles: Rock Band (Xbox 360)](https://github.com/SantiBros/Pepperland-NX/blob/main/README.es.md)**: guitarra y bajo en el control, mi primer port en llegar a la 1.0

Todos en [mi perfil de GitHub](https://github.com/SantiBros).

## Apoyo

Si te gusta este proyecto, puedes apoyar mi trabajo en Ko-fi. ¡Me ayuda a seguir actualizando mis proyectos y crear nuevos!

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/S4I32A0WMU)

## Créditos

Compendium lo hace [**SantiBros**](https://github.com/SantiBros), sobre los hombros de otros:

- **ATLUS** y **SEGA**, que hicieron los juegos de Persona. Por favor, apoya los originales.
- **Los modders** que comparten su trabajo en GameBanana y en otros sitios: Compendium solo instala lo que ellos
  hacen.
- [**Patchwork**](https://github.com/TheRomeoAlfa/patchwork-nx) de TheRomeoAlfa: Compendium está basado en él
  (cliente de GameBanana, descargas, archivos comprimidos, interfaz).
- [**SimpleModManager**](https://github.com/nadrino/SimpleModManager) de nadrino: sus carpetas de mods se pueden
  traer, y su forma de gestionar mods de LayeredFS.
- [**p5rcbt**](https://github.com/Raytwo/p5rcbt) de Raytwo: el plugin opcional.
- [**ShrineFox**](https://docs.shrinefox.com), [**Aemulus**](https://github.com/TekkaGB/AemulusModManager) de
  TekkaGB y [**PyCriCodecs**](https://github.com/Youjose/PyCriCodecs): documentación de los formatos de mods de
  P5R y del formato CPK de CRI. Los parches de tablas, los binarios y la combinación de contenedores de Aemulus
  están portados de sus reglas.
- [**AtlusFileSystemLibrary**](https://github.com/tge-was-taken/AtlusFileSystemLibrary) y
  [**Amicitia**](https://github.com/tge-was-taken/Amicitia) de TGE: los formatos de contenedor PAK de Atlus.
- [**File Emulation Framework**](https://github.com/Sewer56/FileEmulationFramework) de Sewer56: cómo organizan los
  mods de PC sus archivos de FEmulator.
- El [**port de Need for Speed: Most Wanted**](https://github.com/StevensND/nfsmw-nx) de
  [**Steven ND**](https://github.com/StevensND): cómo poner canciones desde una carpeta de MEGA en una Switch, que
  sigue la música de MEGA de Compendium.
- [**mega.py**](https://github.com/odwyersoftware/mega.py): el cifrado de MEGA, usado para probar el de Compendium.
- [**IPSwitch**](https://github.com/3096/ipswitch) de 3096: el formato de parches `.pchtxt`.
- [**CriFsV2Lib**](https://github.com/Sewer56/CriFsV2Lib) y
  [**CRI FileSystem V2 Hook**](https://github.com/Sewer56/CriFs.V2.Hook.ReloadedII) de Sewer56, y
  [**Sonic Audio Tools**](https://github.com/blueskythlikesclouds/SonicAudioTools) de blueskythlikesclouds: cómo se
  leen y se organizan los archivos CPK, y cómo se organizan los mods de PC para Reloaded-II.
- Los ports anteriores de SantiBros, [**NFS Most Wanted 2012 para Switch**](https://github.com/SantiBros/NFSMostWanted2012-Android-Switch)
  y [**Spider-Man 2 (Xbox) para Switch**](https://github.com/SantiBros/SpiderMan2-2004-NX): el repositorio, la
  documentación, las publicaciones y el arte de Compendium siguen su modelo.
- [**Borealis**](https://github.com/xfangfang/borealis) (la versión de xfangfang), [**libnx**](https://github.com/switchbrew/libnx),
  [**devkitPro**](https://devkitpro.org) y [**Atmosphère**](https://github.com/Atmosphere-NX/Atmosphere).
- **libcurl**, **libarchive**, **Mbed TLS**, **zlib**, **nlohmann/json**, **miniaudio** y las demás bibliotecas
  de [THIRD_PARTY.md](THIRD_PARTY.md).
- **Barlow Condensed** de Jeremy Tribby (SIL Open Font License), usada en el banner y el icono.

## Licencia

Compendium es software libre bajo la [Licencia Pública General de GNU v3.0](LICENSE), como Patchwork y
SimpleModManager, en los que se basa. El código de terceros conserva sus propias licencias
([THIRD_PARTY.md](THIRD_PARTY.md)). Los juegos y los mods no se incluyen y esta licencia no los cubre de ninguna
manera.

## Aviso legal

Este es un proyecto no oficial hecho por fans. No está afiliado, respaldado ni patrocinado por ATLUS, SEGA,
Nintendo ni GameBanana. *Persona* es una marca registrada de ATLUS; Nintendo Switch es una marca registrada de
Nintendo. Aquí no se distribuye código ni datos del juego: necesitas tu propia copia. Los mods son obra de sus
autores y se descargan de donde ellos los publican; respeta sus condiciones.

Usar homebrew requiere firmware personalizado, lo que va contra las condiciones de servicio de Nintendo y puede
hacer que una consola sea baneada de los servicios en línea; esa decisión es tuya. El software se ofrece tal
cual, sin garantía (consulta la [LICENCIA](LICENSE)).

---

<div align="center">

Un proyecto de **SantiBros** · Si te gusta, dale una estrella al repositorio ⭐ y compártelo

</div>
