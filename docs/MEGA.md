<div align="center">

[![English](https://img.shields.io/badge/lang-English-dc1e2e?style=for-the-badge)](MEGA.md)
[![Español](https://img.shields.io/badge/idioma-Espa%C3%B1ol-1c2233?style=for-the-badge)](MEGA.es.md)

</div>

# Songs from MEGA

Since 0.0.6, the background music can come from a folder of yours on [MEGA](https://mega.io), as well as from the
SD card. You connect the folder once, pick one of its folders for each section of the app, and Compendium downloads
those songs to the SD card and plays them, in a new random order every time, together with the section's own songs.

## What you need

- A MEGA folder with your songs: **MP3, OGG, FLAC or WAV**. Folders inside it can sort them by section, for example:

  ```
  Compendium NX/
  ├── Persona 5/
  ├── Persona 4 Golden/
  ├── Persona 3 Portable/
  ├── Persona 4 Arena Ultimax/
  └── Persona 3 Reload/
  ```

- The folder's **link**, with its key. In MEGA (the app or mega.nz): open the folder's menu (⋮), choose **Share** or
  **Get link**, then **Copy link**. It looks like `https://mega.nz/folder/AbCdEfGh#Xy12…`: the part after `#` is the
  key, so copy the whole link. Don't choose "send decryption key separately".
- Wi-Fi on the Switch, and room on the SD card for the songs (Compendium checks before downloading).

## Connect it

**Settings → Music → MEGA folder**, then either:

- **Type the link here**: the console's keyboard opens; type or paste the whole link.
- **Send it from my phone**: on the **Add mods** page, choose **Send a link to this Switch**, scan the code with a
  phone on the same Wi-Fi and paste the MEGA link there. Compendium sees it's a MEGA folder and asks whether it's for
  the music. (The Switch shows only the folder's id, never its key.)

Compendium looks at the folder and says **Connected**, with the folder's name next to **MEGA folder**.

## Pick a folder for each section

Under **MEGA folder**, every section has a **Songs from MEGA** row. Press **A** on one and pick:

- **No MEGA folder**: the section plays only its own songs (`switch/Compendium/music/<game>`).
- **The whole folder**: the songs right inside the folder you shared.
- **Any folder inside it** (`Persona 5`, `Persona 5/Battle`…), with how many songs it has and their size.

The sections:

| Section | Plays |
|---|---|
| **Compendium NX** | In every section that has no MEGA folder of its own |
| **Persona 5 Royal** | While you're in Persona 5 Royal's section |
| **Persona 4 Golden, Persona 3 Portable, Persona 4 Arena Ultimax, Persona 3 Reload, Persona 5 Strikers, Persona 5 Tactica** (later) | Kept for when the app supports those games: pick their folders now if you like |

The songs download in the background, one at a time (the status line under the rows says how far it is), and
start playing as soon as the first one is in. **Settings → MEGA folder → Look for new songs** looks at the folder
again: new songs download, and songs you took out of MEGA are deleted from the SD card.

## Disconnect

**Settings → MEGA folder → Disconnect**:

- **Disconnect, keep the songs**: the link is deleted; the songs already downloaded keep playing.
- **Disconnect and delete the songs**: the link and the downloaded songs are deleted.

The folders you picked are kept, so connecting a new link to the same folder (for example after you made a new
link in MEGA) brings everything back. **Delete the songs downloaded from MEGA** frees their space at any time.

## Privacy and security

- **Read-only, and only that folder.** A folder link is MEGA's own way to give access to one folder. With it,
  Compendium can list that folder and download its files, and nothing else: it doesn't see the rest of your
  account.
- **No sign-in, no password.** Compendium never asks for your MEGA email or password, and never signs in. MEGA has
  no way to let an app into an account without its password (no "sign in with MEGA" for apps), and typing your
  password into a homebrew app would be the opposite of safe, so a link is used instead.
- **Nothing is changed in MEGA.** The app makes only two kinds of requests: list the folder, and get a song's
  download address. It never uploads, renames, moves or deletes anything; it doesn't have the code to.
- **Encrypted end to end.** MEGA's servers never see the key; songs arrive encrypted (over HTTPS) and are decrypted
  on the console. Each song is checked with MEGA's own integrity check before it's kept: a damaged or tampered one
  is thrown away.
- **The link stays on your console, encrypted.** It's kept in `switch/Compendium/mega.json`, encrypted (AES-256-GCM)
  with a key made from your console's serial number and a random value (`secret.bin`): copied off the SD card or
  shared, the file doesn't open on another console. It's never written to `log.txt`, never sent anywhere but to
  MEGA, and never shown on screen.
- **Your choice to remove it.** Disconnecting deletes the link from the console. To stop the link working
  everywhere, remove it in MEGA too (the folder's menu → **Manage link** → **Remove link**).
- **Anyone with the link can read the folder**, so share it only with yourself: don't post it in an issue or a
  screenshot. If you think someone else has it, remove the link in MEGA and make a new one.

What's kept on the SD card:

| File | What |
|---|---|
| `switch/Compendium/mega.json` | The link (encrypted), the folder's name, the folder picked for each section |
| `switch/Compendium/secret.bin` | The random value the encryption key is made from |
| `switch/Compendium/music/mega/` | The songs downloaded, by folder |

## When something goes wrong

| It says | What to do |
|---|---|
| That isn't a MEGA folder link | Copy the whole link, with the part after `#`. A link to a single file (`/file/`) won't do: share the folder. |
| The folder of this link doesn't exist any more / doesn't give access any more | The link was removed or the folder deleted. Make a new link in MEGA and connect it: your folder choices are kept. |
| The link's key doesn't open this folder | The key after `#` is wrong or cut. Copy the link again. |
| MEGA's transfer limit … has been reached | MEGA limits how much a connection can download for free. Try again later: songs already downloaded keep playing. |
| There isn't room on the SD card | Free some space, or pick a smaller folder. |
| Couldn't reach MEGA | Check the Wi-Fi and the console's date and time (needed for secure connections). |
| The MEGA link kept here can't be opened on this console | The SD card was moved to another console, or `mega.json` was changed. Connect the link again. |

The way Compendium reads MEGA folders follows [Steven ND](https://github.com/StevensND)'s
[Need for Speed: Most Wanted port](https://github.com/StevensND/nfsmw-nx), which plays songs from a MEGA folder the
same way. The technical details are in [TECHNICAL.md](TECHNICAL.md#songs-from-mega).
