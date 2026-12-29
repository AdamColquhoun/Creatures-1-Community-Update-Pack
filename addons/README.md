# Bundled Official Updates & Add-Ons

This folder contains the updated game data and official add-ons included in the *Creatures 1* Community Update Pack, organized to match the game's directory layout.

## Contents

- **`official_updates/`** — Official v1.04 world (`Eden.sfc`) with script fixes, updated `allchemicals.str`, `Submarine SWS.cob`, and external Object Injector bitmaps.
- **`life_kit_1/`** — Official Life Kit #1 Deluxe: Forest Norns & Ron Norns (with missing `b405.att`), `Nancy`, `Sid`, `Foxy`, and `Vixy` exports, 6 repaired objects (plus new `Tendril.rcb`), and Life Kit Help.
- **`object_packs/`** — Official Object Packs 1 & 2: all 11 repaired objects, removers, sprites, and sounds.
- **`christmas_packs/`** — Official Christmas Packs '96 & '97 (all 17 repaired seasonal objects/removers) plus Santa Norn '96 (`santa.exp`) and Santa Norn '97 (`santa2.exp`).
- **`official_breeds/`** — Purple Mountain Norns (`Aaron`, `Sandy`, repaired male head sprites, and `e414.att` / `d464.att`) and the 6 CyberLife Six Pack Norns (`Buffy`, `Dion`, `Jarvis`, repaired `Melvin`, `Sharla`, and `Teesha`).

## Alternative Installation Scripts

Most users should run `Creatures1_Community_Update_Pack_Setup.exe` from the Releases page. If you prefer installing from these files directly:

- **Python (Linux / macOS / Windows):**
  ```sh
  python3 tools/install_addons.py /path/to/Creatures
  ```
- **Windows 95 / 98 / NT4 / 2000 Batch Script** (data & add-ons only, run from inside `addons\`):
  ```bat
  install_addons.bat "C:\Program Files\Creatures"
  ```
