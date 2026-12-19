# TamaPoke web installer — Mrs. Spock - Version - Germany

A one-click page that flashes the firmware, loads the sprites and (since 7.11) backs up and restores
the save game from the browser (Chrome/Edge), with no Arduino or drivers. It uses
[ESP Web Tools](https://esphome.github.io/esp-web-tools/) to flash and **Web
Serial** to push the sprites to the SD card with the firmware's `PUT` protocol and to
read and write the save game with the `SAVEINFO` / `SAVEGET` / `SAVEPUT` commands.

## Contents

| File | Purpose |
|---|---|
| `index.html` | the page (flashing + sprite loader + save backup / restore) |
| `manifest.json` | ESP Web Tools config: the four firmware parts and their flash offsets. Its `version` is shown in the page heading |
| `firmware/TamaPoke.ino.bootloader.bin` | flashed at `0x0` |
| `firmware/TamaPoke.ino.partitions.bin` | flashed at `0x8000` |
| `firmware/boot_app0.bin` | flashed at `0xe000` |
| `firmware/TamaPoke.ino.bin` | the program, flashed at `0x10000` |
| `gen1-kanto.pak`, `gen2-johto.pak`, `gen3-hoenn.pak`, `gen4-sinnoh.pak` | the four sprite packs (TPAK bundles), see below |

The firmware is flashed as four parts, **not** as one merged 16 MB image. The merged
image also contains the empty save-game area and would erase the saved Pokémon even
when "Erase" is not ticked. With the four parts, a normal install keeps the save.

Everything else in an Arduino export folder (`.elf`, `.map`, `.merged.bin`,
`*_flashed.bin`, `sdkconfig`, `flash_args`, `partitions.csv`, `build.options.json`)
is not used by the page and can be deleted.

## The four sprite packs

| Pack | File | Size | Contents |
|---|---|---|---|
| 1 of 4 | `gen1-kanto.pak` | ≈ 42 MB | Generation 1 · Pokémon #1–151 |
| 2 of 4 | `gen2-johto.pak` | ≈ 29 MB | Generation 2 · Pokémon #152–251 |
| 3 of 4 | `gen3-hoenn.pak` | ≈ 40 MB | Generation 3 · Pokémon #252–386 |
| 4 of 4 | `gen4-sinnoh.pak` | ≈ 35 MB | Generation 4 · Pokémon #387–493 |

About 147 MB in total.

- Each pack has its own button. If a pack is interrupted, press **its** button again:
  it continues with the file where it stopped. "start this pack over" restarts it.
  The other packs do not have to be repeated.
- **`thumbs.bin`** (the Pokédex thumbnails of all 493 Pokémon) is contained in every pack,
  always the same complete version. Therefore the order of the packs does not matter and
  repeating a pack can never overwrite it with an older one.

## Back up and restore the save game (since 7.11)

Step 3 of the page. The save game (the pet, the Pokédex, medals and the settings: language, look, sound,
brightness) lives in the board's flash memory (NVS namespace `tamapoke`). The page can read it into a
file on the computer and put it back on the board. The sprites on the microSD are **not** part of it.

**What the user sees**

- **Back up save** reads the save from the board and downloads
  `TamaPokeMrsSpock_V<firmware>_<YYYY-MM-DD>.json` (for example `TamaPokeMrsSpock_V7.11_2026-12-16.json`).
- **Open backup file…** shows what is inside, without a board: file name, date, Pokédex progress (`x / 493`),
  the active Pokémon (`N.025 Pikachu`, or just `Egg` for an egg) and the firmware version it was made with.
  With a board connected the same table shows what is on the board now, and warns if the board has more
  Pokédex entries than the file.
- **Restore to the board…** asks first. By default it saves a copy of the board's current save before
  anything is changed (`…_before-restore.json`); the box can be unticked. Then the file is sent, the board
  checks and writes it, and restarts.
- **Don't copy a save onto an older program version.** A file made with version X may only go onto a board
  running X or newer. The page blocks a too-new file (red box, button disabled) and the firmware refuses it
  too (`ERR NEWER`). Older files on newer boards are fine: keys missing in the file get the game's defaults.
- **No time is caught up.** After a restore the pet continues exactly where it was when the backup was
  made. Without this, the first start would compute all the time since the backup and every pet would have
  run away. The time stamps in the file (cooldowns, care and sleep timers, …) are moved to "now"; values
  tied to the calendar are left as they are.
- Needs firmware 7.11 or newer on the board. Older firmware ignores `SAVEINFO`; the page then offers
  nothing but the file viewer. A normal install of 7.11 (without "Erase device") keeps the save. Close the
  step-1 install window before connecting; reload this page before using step 1 again (only one program
  can use the port at a time).
- **How the page finds out what the board runs** (since 7.12; 7.11 gave up after 4.5 s of silence and
  called that "older"). Right after connecting it sends `SAVEINFO`. Firmware before 7.11 ignores the
  command, and a board that restarts when the port is opened does not listen for a few seconds, so the
  page asks again every 2 s for 6 s. It also reads the first line every firmware prints when it starts,
  `TamaPoke fw v<version>`:
  - a version below 7.11 → "firmware 7.10 is older than 7.11" at once, nothing to wait for;
  - 7.11 or newer → the board is starting: the page asks again right away and waits up to 20 s more
    (30 s at most in total);
  - no answer and no such line → "no answer from the board". That is **not** proof of an old firmware:
    the board may still be starting, may run firmware older than 7.11, or may not be the board you meant.
    **Check again** asks once more on the same connection.

  The step-3 log shows what happened (`The board has just started …`, `Board says: …`, `No answer to
  SAVEINFO after … s`).

**Commands** (115200 baud, one command per line, `\n` as line end; `\r\n` only for `DONE`)

| Command | Answer |
|---|---|
| `SAVEINFO` | `SAVE 1 <fw>`, `I <dex> <total> <species> <egg 0/1> <NAME>`, `DONE`. Reads RAM only, writes nothing |
| `SAVEGET` | the same two lines, then one `K <key> <type> <value>` per stored value (104 values), then `END <crc32>`. The game saves first |
| `SAVEPUT <n>` | `OK`, then `n` bytes (32 … 32768) in blocks of 2048, each block answered with `#`; then `DONE` and a restart, or `ERR <CODE> [detail]` |

Value types: `u8`, `bool`, `u16`, `i16`, `u32` as strict decimal (no leading zeros, no `+`, no `-0`),
`bytes` as lowercase hex (2 characters per byte), `str` as lowercase hex of the text (`-` = empty).
`crc32` is CRC-32 (IEEE) over all lines before `END`, each with its `\n`, as 8 lowercase hex digits.

Error codes: `NVS` (cannot open the save memory), `SIZE`, `MEM`, `TIMEOUT`, `FORMAT`, `CRC`, `NEWER` (detail:
version of the file), `KEY`, `TYPE`, `VALUE`, `DUP`, `MISSING` (detail: `dexn`), `WRITE` (detail: the key; the
previous save was put back), `ROLLBACK` (the previous save could only be put back in part).

**The file** is JSON; every value is kept exactly as the board wrote it, so the page can rebuild the lines and
check the checksum:

```json
{
  "format": "TamaPokeMrsSpock-Save",
  "formatVersion": 1,
  "firmware": "7.11",
  "created": "2026-12-16T14:09:12.345Z",
  "info": { "dex": 100, "dexTotal": 493, "species": 25, "name": "PIKACHU", "egg": false },
  "entries": [ { "k": "full", "t": "u8", "v": "63" }, { "k": "dexn", "t": "i16", "v": "25" } ],
  "crc32": "1a2b3c4d"
}
```

**Safety design**

1. The page checks the file completely (format, checksum, every key, type and value) before it touches the
   board; a damaged or edited file is refused. Nothing from the file is ever inserted as HTML.
2. The firmware receives the whole file into RAM and checks it again (checksum, format, version, key
   whitelist, type, value, duplicates, ranges that would otherwise be able to crash the game, `dexn` present).
   Until then nothing is written.
3. Writing: `init=0` first, all values, everything read back and compared, `init=1` last. If anything fails
   the previous save is put back (every key is tried, even after a failure) and the running game saves itself
   again. If the power fails in the middle, `init` stays 0 and the next start is a fresh egg; restoring the
   file again repairs it.
4. After `DONE` the board restarts; the running game does not save over the restored data.

**For developers:** the firmware side is `savexfer.cpp/.h`; `SX_TBL` there must list every NVS key the game
writes (`precheck_711.py` compares the table and the sources in both directions). If the format ever changes,
raise `formatVersion`; the page already refuses files of a newer format.

## Updating the firmware

1. In the Arduino IDE: **Sketch → Export Compiled Binary**.
2. Copy `TamaPoke.ino.bin`, `TamaPoke.ino.bootloader.bin`, `TamaPoke.ino.partitions.bin`
   and `boot_app0.bin` from the export folder into `firmware/`.
3. Set the new `version` in `manifest.json`. The page heading and tab title follow it.
   (`index.html` contains the same number once as a fallback in `<span id="ver">` and
   in `<title>`; change it too if you open the page without a server.)

## Test locally

Web Serial and ESP Web Tools need a **secure context**: `https://` or
`http://localhost`. Opening `index.html` by double-click (`file://`) does not work.

```bash
cd web && python3 -m http.server 8000
# open http://localhost:8000 in Chrome or Edge
```

## microSD handling (since 6.73)

The firmware never formats the card by itself at start-up (earlier versions did, so a short contact
glitch at power-on could wipe all sprites). Before loading a pack the page sends `SDSTAT`; if the
board cannot read the card, the page asks and only then sends `SDFORMAT`, which formats the card only
if it cannot be mounted (a readable card is never touched). Older firmware ignores `SDSTAT`.

## End-user flow

1. **Install TamaPoke** flashes the firmware (pick the USB port; leave "Erase device"
   unticked to keep your Pokémon, tick it on a fresh board).
2. **Connect board**, then **Load pack 1 / 2 / 3 / 4** one after another. Close the step-1
   tab first: only one program can use the port at a time.
3. Restart the board (hold PWR to switch off, press PWR again), choose your starter
   and play.
4. Optional, any time: **Back up save** puts the pet, Pokédex and settings into a file on the
   computer; **Open backup file…** and **Restore to the board…** bring it back (see above).

The firmware switches itself off after 5 minutes without a touch, even on USB, and a
transfer is not counted as a touch. While loading, tap the board's screen every few
minutes. If it switched off anyway, switch it on again, press **Connect board**, and
continue with the pack that was interrupted.

## Hosting

- The page works on any static host with HTTPS (for example GitHub Pages).
- GitHub warns about files above 50 MB and rejects files above 100 MB. The largest
  pack is about 42 MB.

All sprites are from PMD SpriteCollab, CC BY-NC (non-commercial sharing with
attribution is allowed). Pokémon is a ™ of Nintendo / Game Freak. Non-commercial project.

## If the page says "no answer from the board"

1. Wait a few seconds and press **Check again** (the board may have been starting).
2. Ask the board yourself with the Arduino IDE: reload this page first (so the port is free), open the
   **Serial Monitor**, set 115200 baud and the line ending **Newline**, type `SAVEINFO` and press Enter.
   Firmware 7.11 or newer answers with three lines: `SAVE 1 <version>`, `I …` and `DONE`. Resetting the
   board prints `TamaPoke fw v<version>` first. No answer there either → the board runs an older program (or it is
   not the board you meant).
3. Install 7.11 or newer with step 1 (a normal install without "Erase device" keeps the save), reload the
   page and connect again.

## Limitations

- Desktop **Chrome/Edge** only (Web Serial is not available in Firefox or Safari).
- Backup and restore need firmware 7.11 or newer on the board. A restore needs the board to be switched on
  and not busy with a sprite pack; the board restarts afterwards, so press **Connect board** again.
- A backup holds exactly one save. Keep several files if you want several states (the date is in the name).
