# Where Is This From

A Cyberpunk 2077 mod that shows which mod an item, vehicle, quest or place comes from.

**Download:** [Nexus Mods](https://www.nexusmods.com/cyberpunk2077/mods/42387). This repository only holds the source code and test builds.

In the code and on disk the mod is called `ModOrigins`.

Version 1.0 shows the origin of items and vehicles. Quests and places are planned.

## What it shows

- **Items:** The last line of the tooltip names the mod, in the inventory, at vendors and ripperdocs, when crafting and when looting.
- **Vehicles:** The window for calling a vehicle names the mod of the selected vehicle.
- **Changes:** If other mods change an item or vehicle, they are listed too. This also covers content of the base game.
- **Copies:** Some store mods sell copies of existing items. The tooltip then names the original and the mod that made the copy, for example "Base game, copy from IconicShops (Nexus 7215)".

Texts are in English and German.

## How it works

A RED4ext plugin builds an index in the background while the game starts:

1. **File to mod:** `vortex.deployment.json` lists which mod every installed file belongs to. With Mod Organizer 2, the mod folders and their `meta.ini` are used. For mods that were installed by hand, folder names are used, without a Nexus ID.
2. **Record to file:** Tweak files (`r6/tweaks`) are read with the same rules as in TweakXL. This covers items and vehicles.
3. **Script records:** Records that CET or redscript mods create are found by their full name in the scripts of mods that create records.

Each result says how reliable it is:

| Status | Meaning |
|---|---|
| `Vanilla` | Part of the base game |
| `Certain` | Defined in a tweak file of the mod |
| `Probable` | Found by name in the scripts of the mod |
| `Unknown` | Added by a mod, but it can't be told which one |

Other mods that change the same record are listed separately. This covers tweak files, and scripts that call `SetFlat` with the full name of the record.

A record counts as a copy if it is based on another record and only sets properties like price, quality or stats. If several mods define the same record, the first one wins, but a mod that gives it a name, a look or a function wins over a bare copy.

## For modders

```swift
let info = ModOrigins.Find(ItemID.GetTDBID(itemID));
// info.status, info.modName, info.nexusId, info.changedBy, info.copiedBy, info.copiedById
```

## Requirements

- Cyberpunk 2077 2.51
- [RED4ext](https://www.nexusmods.com/cyberpunk2077/mods/2380)
- [redscript](https://www.nexusmods.com/cyberpunk2077/mods/1511)
- Optional: [Mod Settings](https://www.nexusmods.com/cyberpunk2077/mods/4885) to change the options in the game menu

## Mod names

`names.json` maps Nexus IDs to names, for mods whose files have names like "Main File". To add your own, create
`red4ext/plugins/ModOrigins/names.user.json`:

```json
{ "12345": "Name of the mod" }
```

## Building

The core has no game dependencies and builds on any system. The plugin needs Windows and Visual Studio.

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release
```

`mod-origins-scan <game folder>` runs the index without the game.

## License

MIT, see [LICENSE](LICENSE). Third-party licenses are in [THIRD_PARTY_LICENSES](THIRD_PARTY_LICENSES).
