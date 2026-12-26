# Mod Origins

A Cyberpunk 2077 mod that shows which mod an item, vehicle, quest or place comes from.

**Status: early development.** Version 0.1 only builds the index and writes a report. Nothing is shown in the game yet.

**Download:** The mod will be released on Nexus Mods. This repository only holds the source code and the test builds.

## How it works

A RED4ext plugin builds an index in the background while the game starts:

1. **File to mod:** `vortex.deployment.json` lists which mod every installed file belongs to. Without Vortex, folder names are used.
2. **Record to file:** Tweak files (`r6/tweaks`) are read with the same rules as in TweakXL. This covers items and vehicles.
3. **Script records:** Records that CET or redscript mods create are found by their full name in the scripts of mods that create records.

Each result says how reliable it is:

| Status | Meaning |
|---|---|
| `Vanilla` | Part of the base game |
| `Certain` | Defined in a tweak file of the mod |
| `Probable` | Found by name in the scripts of the mod |
| `Unknown` | Added by a mod, but it can't be told which one |

Other mods that change the same record are listed separately.

## For modders

```swift
let info = ModOrigins.Find(ItemID.GetTDBID(itemID));
// info.status, info.modName, info.nexusId, info.changedBy
```

## Requirements

- Cyberpunk 2077 2.51
- [RED4ext](https://www.nexusmods.com/cyberpunk2077/mods/2380)
- [redscript](https://www.nexusmods.com/cyberpunk2077/mods/1511)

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
