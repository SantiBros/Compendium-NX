<div align="center">

[![English](https://img.shields.io/badge/lang-English-1c2233?style=for-the-badge)](MEGA.md)
[![Español](https://img.shields.io/badge/idioma-Espa%C3%B1ol-dc1e2e?style=for-the-badge)](MEGA.es.md)

</div>

# Canciones desde MEGA

Desde la 0.0.6, la música de fondo puede venir de una carpeta tuya en [MEGA](https://mega.io), además de la
tarjeta SD. Conectas la carpeta una vez, eliges una de sus carpetas para cada sección de la app, y Compendium baja
esas canciones a la tarjeta SD y las pone, en un orden aleatorio nuevo cada vez, junto con las canciones propias de
la sección.

## Qué necesitas

- Una carpeta de MEGA con tus canciones: **MP3, OGG, FLAC o WAV**. Puede tener carpetas dentro para ordenarlas por
  sección, por ejemplo:

  ```
  Compendium NX/
  ├── Persona 5/
  ├── Persona 4 Golden/
  ├── Persona 3 Portable/
  ├── Persona 4 Arena Ultimax/
  └── Persona 3 Reload/
  ```

- El **enlace** de la carpeta, con su clave. En MEGA (la app o mega.nz): abre el menú de la carpeta (⋮), elige
  **Compartir** u **Obtener enlace** y luego **Copiar enlace**. Se ve así: `https://mega.nz/folder/AbCdEfGh#Xy12…`;
  lo que va después de `#` es la clave, así que copia el enlace entero. No elijas "enviar la clave por separado".
- Wi-Fi en la Switch y espacio en la tarjeta SD para las canciones (Compendium lo comprueba antes de bajarlas).

## Conectarla

**Ajustes → Música → MEGA folder** (carpeta de MEGA) y luego:

- **Type the link here** (escribirlo aquí): se abre el teclado de la consola; escribe o pega el enlace entero.
- **Send it from my phone** (enviarlo desde el móvil): en la página **Add mods**, elige **Send a link to this
  Switch**, escanea el código con un móvil en la misma Wi-Fi y pega ahí el enlace de MEGA. Compendium ve que es una
  carpeta de MEGA y pregunta si es para la música. (La Switch muestra solo el identificador de la carpeta, nunca su
  clave.)

Compendium mira la carpeta y dice **Connected** (conectada), con el nombre de la carpeta junto a **MEGA folder**.

## Elegir una carpeta para cada sección

Debajo de **MEGA folder**, cada sección tiene una fila **Songs from MEGA** (canciones desde MEGA). Pulsa **A** en una
y elige:

- **No MEGA folder** (ninguna): la sección pone solo sus propias canciones (`switch/Compendium/music/<juego>`).
- **The whole folder** (la carpeta entera): las canciones que están directamente en la carpeta que compartiste.
- **Cualquier carpeta de dentro** (`Persona 5`, `Persona 5/Battle`…), con cuántas canciones tiene y cuánto ocupan.

Las secciones:

| Sección | Suena |
|---|---|
| **Compendium NX** | En todas las secciones que no tienen carpeta de MEGA propia |
| **Persona 5 Royal** | Mientras estás en la sección de Persona 5 Royal |
| **Persona 4 Golden, Persona 3 Portable, Persona 4 Arena Ultimax, Persona 3 Reload, Persona 5 Strikers, Persona 5 Tactica** (later, más adelante) | Se guardan para cuando la app sea compatible con esos juegos: si quieres, elige ya sus carpetas |

Las canciones se bajan en segundo plano, de una en una (la línea de estado bajo las filas dice cómo va), y empiezan a
sonar en cuanto llega la primera. **Ajustes → MEGA folder → Look for new songs** (buscar canciones nuevas) vuelve a
mirar la carpeta: se bajan las nuevas y se borran de la tarjeta SD las que quitaste de MEGA.

## Desconectar

**Ajustes → MEGA folder → Disconnect** (desconectar):

- **Disconnect, keep the songs**: se borra el enlace; las canciones ya bajadas siguen sonando.
- **Disconnect and delete the songs**: se borran el enlace y las canciones bajadas.

Las carpetas que elegiste se guardan, así que al conectar un enlace nuevo de la misma carpeta (por ejemplo, después de
crear otro en MEGA) vuelve todo. **Delete the songs downloaded from MEGA** libera su espacio cuando quieras.

## Privacidad y seguridad

- **Solo lectura, y solo esa carpeta.** Un enlace de carpeta es la forma que tiene MEGA de dar acceso a una carpeta.
  Con él, Compendium puede ver esa carpeta y bajar sus archivos, nada más: no ve el resto de tu cuenta.
- **Sin iniciar sesión, sin contraseña.** Compendium nunca te pide el correo ni la contraseña de MEGA y nunca inicia
  sesión. MEGA no tiene forma de dejar entrar a una app en una cuenta sin su contraseña (no hay "iniciar sesión con
  MEGA" para apps), y escribir tu contraseña en una app homebrew sería lo contrario de seguro, así que se usa un
  enlace.
- **No se cambia nada en MEGA.** La app solo hace dos tipos de peticiones: ver la carpeta y pedir la dirección de
  descarga de una canción. Nunca sube, renombra, mueve ni borra nada; no tiene el código para hacerlo.
- **Cifrado de extremo a extremo.** Los servidores de MEGA nunca ven la clave; las canciones llegan cifradas (por
  HTTPS) y se descifran en la consola. Cada canción se comprueba con la verificación de integridad de MEGA antes de
  guardarla: si llega dañada o alterada, se descarta.
- **El enlace se queda en tu consola, cifrado.** Se guarda en `switch/Compendium/mega.json`, cifrado (AES-256-GCM)
  con una clave hecha a partir del número de serie de tu consola y un valor aleatorio (`secret.bin`): copiado fuera
  de la tarjeta SD o compartido, el archivo no se abre en otra consola. Nunca se escribe en `log.txt`, nunca se envía
  a nada que no sea MEGA y nunca se muestra en pantalla.
- **Tú decides quitarlo.** Al desconectar se borra el enlace de la consola. Para que deje de funcionar en todas
  partes, quítalo también en MEGA (menú de la carpeta → **Gestionar enlace** → **Eliminar enlace**).
- **Cualquiera con el enlace puede leer la carpeta**, así que no lo compartas: no lo pongas en un issue ni en una
  captura. Si crees que otra persona lo tiene, elimina el enlace en MEGA y crea uno nuevo.

Lo que se guarda en la tarjeta SD:

| Archivo | Qué |
|---|---|
| `switch/Compendium/mega.json` | El enlace (cifrado), el nombre de la carpeta y la carpeta elegida para cada sección |
| `switch/Compendium/secret.bin` | El valor aleatorio del que sale la clave de cifrado |
| `switch/Compendium/music/mega/` | Las canciones bajadas, por carpeta |

## Si algo falla

| Dice | Qué hacer |
|---|---|
| That isn't a MEGA folder link (no es un enlace de carpeta de MEGA) | Copia el enlace entero, con lo que va después de `#`. Un enlace a un solo archivo (`/file/`) no sirve: comparte la carpeta. |
| The folder of this link doesn't exist any more / doesn't give access any more (la carpeta ya no existe o el enlace ya no da acceso) | Se eliminó el enlace o la carpeta. Crea un enlace nuevo en MEGA y conéctalo: tus carpetas elegidas se guardan. |
| The link's key doesn't open this folder (la clave no abre la carpeta) | La clave después de `#` está mal o cortada. Vuelve a copiar el enlace. |
| MEGA's transfer limit … has been reached (límite de transferencia) | MEGA limita cuánto puede bajar gratis una conexión. Prueba más tarde: las canciones ya bajadas siguen sonando. |
| There isn't room on the SD card (no hay espacio) | Libera espacio o elige una carpeta más pequeña. |
| Couldn't reach MEGA (no se pudo llegar a MEGA) | Revisa la Wi-Fi y la fecha y hora de la consola (las conexiones seguras las necesitan). |
| The MEGA link kept here can't be opened on this console (el enlace guardado no se abre en esta consola) | La tarjeta SD pasó a otra consola o se cambió `mega.json`. Vuelve a conectar el enlace. |

La forma en que Compendium lee las carpetas de MEGA sigue el
[port de Need for Speed: Most Wanted](https://github.com/StevensND/nfsmw-nx) de [Steven ND](https://github.com/StevensND),
que pone canciones desde una carpeta de MEGA de la misma manera. Los detalles técnicos están en
[TECHNICAL.md](TECHNICAL.md#songs-from-mega) (en inglés).
