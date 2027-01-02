<h1 align="center">Creatures 1 — Community Update Pack</h1>

<p align="center">
  <img src="assets/title.png" alt="Creatures 1 title screen" width="480">
</p>

A standalone bug-fix, stability, and official content **Update Pack for *Creatures 1* (1996)**.

---

## Changelog

### Health Kit and kit startup
- **Health Kit** opens with the selected creature and can be closed and reopened from the game.
- **Setup** now quotes the paths to the game and its kits when registering them with Windows. To repair an existing installation, rerun setup with **Rebuilt & Fixed Executables** selected.

### Local startup and Object Injector display
- **Launcher.exe** starts the installed game without a CD or the original intro sequence. Keep the game data installed locally. The installer backs up the original launcher in `Backup\original_exes`.
- **Object Injector** shows separate Cover and Objects tabs with distinct icons. The Life Kit layout uses the original object list and preview. Select an object to add it or run its matching remover. Browse opens another object file and lists its folder.

### New worlds and Object Injector
- **File → New** loads the objects and scripts from `Eden.sfc`. Saving writes to `World.sfc`. Back up your current world before starting over. The explicit `doctor` authoring mode still creates a blank map.
- **Object Injector** opens without a selected creature. Previewing a file leaves it unchanged.
- **CAOS** accepts extra spaces in numeric arguments such as the event number in Coconuts. Removers running in instant mode can finish multiple `scrx` commands before the injector closes the macro.

### Compatibility & Installer
- **Windows 95, 98, NT4 & 2000 Support:** Fully compatible across Windows 95, Windows 98, Windows NT 4.0, and Windows 2000 (including non-admin accounts) with no extra runtime packages required.
- **Standalone Windows Installer:** Single-file setup (`Creatures1_Community_Update_Pack_Setup.exe`) that automatically detects your *Creatures 1* or GOG folder, lets you choose which packs to install, backs up original files into `Backup\`, registers all 9 applet kits so they launch straight from the toolbar, verifies every extracted file, and supports silent installs (`/S /D=C:\Program Files\Creatures`).
- **Developer Mode On by Default:** Developer menus and debug tools are enabled out of the box (can be disabled in the registry by setting `"Privileges"` to `"Off"` or `"0"`).

### Engine & Applet Kit Fixes
- **Stability & Bug Fixes:** Fixed over 300 bugs across the main game and all 9 applet kits (`Breeder's Kit`, `Funeral Kit`, `Hatchery`, `Health Kit`, `Object Injector`, `Observation Kit`, `Owner's Kit`, `Science Kit`, and `Score Kit`), including crashes, memory, graphics, and DirectSound leaks, text truncation, file-reading errors, and pause/minimise timer glitches.
- **Better Memory Management:** Expanded the sprite gallery cache to 8 MB so custom breeds and add-on objects run smoothly without thrashing disk reads.
- **Biochemistry, Speech & Brain Fixes:** Fixed mutated bacteria assigning invalid toxin IDs, prevented chemical reaction wrap-around, cleared residual infections on creature load, fixed speech learning and baby-talk crashes on vowel-only words, fixed gait lookup off-by-one errors, and prevented duplicate genome monikers on disk.
- **CAOS & World Engine Fixes:** Fixed a DDE macro use-after-free crash when kits poll the game, bounded CAOS string and DDE reply buffers, linked lifts and call buttons cleanly on removal, flushed queued messages and stimuli when switching worlds, and fixed climate band boundaries.
- **Applet Kit Repairs:**
  - **Health Kit:** Fixed the drive monitors reading chemicals 1–16 instead of actual creature drives 0–15, fixed the cold/hot thermometers, and rebound the brain scanner when switching creatures.
  - **Observation Kit:** Expanded the creature overview buffer to 16 KB so large populations no longer truncate or crash, and fixed double-free and tab-restoration bugs.
  - **Object Injector:** Removed the 1997/1998 expiry-date lockouts on official `.cob` packs, added `.rcb` remover support and `<Main Directory>\Objects` as the default browse folder, and expanded the script buffer to 64 KB.
  - **Breeder's Kit:** Protected the built-in `Aphro` item file from accidental overwrite on load failure, fixed DirectSound slot allocation, and clamped fertility and pregnancy graphs.
  - **Science Kit:** Fixed custom themes loading from `<Main Directory>\themes.str`, fixed brain lobe gene totals, and rebound the live scanner on creature changes.
  - **Owner's Kit, Funeral Kit, Score Kit & Hatchery:** Fixed owner and graveyard register truncation, negative score display and scrollbar tracking, Hatchery window sizing and unlinked close handling, and DirectSound buffer release leaks across every kit.

### Official Updates & Add-Ons Included
- **Official v1.04 Update:** Includes the v1.04 game update, updated chemical list (`allchemicals.str`), `Submarine SWS.cob`, and all external Object Injector interface bitmaps.
- **Life Kit #1 Deluxe:** Forest Norns and Ron Norns (with the missing `b405.att` body-data file restored), exported Norns (`Nancy`, `Sid`, `Foxy`, and `Vixy`), `Observation Kit`, `Object Injector` v2, 6 Life Kit objects, and Life Kit Help.
- **Official Object Packs 1 & 2:** All 11 official objects and removers (`Albian Carrot Beetle`, `Carrot variation`, `Honey Jars`, `Smashing Jugs`, `Bed Time Bear`, `Bees and Hive Upgrade`, `Cave Fly`, `Cloud Butterfly`, `Coconuts`, `Shee Seed Launcher`, and `Solution X`).
- **Official Christmas Packs '96 & '97 + Santa Norns:** All 17 seasonal objects and removers, plus Santa Norn '96 (`santa.exp`) and Santa Norn '97 (`santa2.exp`).
- **Official Breed Packs:** Purple Mountain Norns (`Aaron` and `Sandy`, including the official male head sprite fix and `e414.att` / `d464.att` body data) and all 6 CyberLife Six Pack Norns (`Buffy`, `Dion`, `Jarvis`, `Melvin`, `Sharla`, and `Teesha`).

### World, Breed & Agent Fixes
- **Default World (`Eden.sfc`):** Fixed an unmatched `endi` in the global retreat script that stopped healthy Norns from playing their retreat animation, and cleaned up uninitialized status-bar state.
- **Six Pack (`Melvin.exp`):** Repaired a corrupted organ byte in emitter gene 11 so Melvin's biochemistry functions properly after import.
- **Agent & Remover Repairs:**
  - **Shee Seed Launcher:** Split two concatenated scripts in `OBJ[0]` so both install properly, and removed an extra `endi` in `OBJ[7]`.
  - **Cloud Butterfly & Solution X:** Removed leftover developer debug popups (`dbgm` / `dbgv`), removed `wait` inside `inst`, and fixed a garden movement variable typo in `Cloud Butterfly`.
  - **Crystal Ball:** Removed `wait` inside `inst` during installation.
  - **Restraining Cage & Cage Control Box:** Restored fresh, unused injection quantities.
  - **Christmas '96 & '97 Packs:** Added missing `endm` terminators to `XmasMistletoe`, `XmasSnowman`, `XmasTurkey`, and `Cheese`, fixed `2555 -> 255` quantity typos in `Christmas Cracker.rcb`, `Christmas Fireplace.rcb`, and `Christmas Pudding.rcb`, and added missing `scrx` script cleanup commands.
  - **Tendril:** Added a matching `Tendril.rcb` remover file.

---

## Installing

1. Download **`Creatures1_Community_Update_Pack_Setup.exe`** from the [Releases](../../releases) page.
2. Double-click the installer on Windows 95, Windows 98, Windows NT 4.0, or Windows 2000, confirm your *Creatures 1* folder, and click **Install**.

Original executables and `Eden.sfc` are automatically backed up into your game's `Backup\` folder.

- **Silent Install:** `Creatures1_Community_Update_Pack_Setup.exe /S /D=C:\Program Files\Creatures`
- **Alternative Scripts:** See [addons/README.md](addons/README.md) for standalone Python and Windows batch installation scripts.
