# ItemMovingFrameworkNG (SKSE)

Source code of **Item Moving Framework NG**, an SKSE framework for Skyrim Special Edition (1.5.97)
and Anniversary Edition (1.6.x). It moves items between any two references (containers, NPCs, the
player, placed objects) by INI rules, when a Papyrus script asks for it. Nothing runs in the background.

Download the ready-to-use mod on Nexus Mods:
https://www.nexusmods.com/skyrimspecialedition/mods/172983

## Papyrus

```papyrus
ItemMovingFrameworkNG.MoveAll("MyProfile")                       ; all subprofiles of config.ini
ItemMovingFrameworkNG.MoveProfile("MyProfile", "Weapons")        ; one subprofile
ItemMovingFrameworkNG.MoveSubProfiles("MyProfile", "Armor,Food") ; several, in order
ItemMovingFrameworkNG.SortPath("MyProfile/Folder/Sub")           ; folder call
```

The script is in `papyrus/ItemMovingFrameworkNG.psc`.

## Profiles

`Data\SKSE\Plugins\ItemMovingFrameworkNG\Profiles\<profile>\`

- `config.ini`: `[General] SubProfiles = A,B,C` (run left to right) or `SubProfileFolders = X,Y`
- one INI per subprofile:

```ini
[Source]
Plugin = MyMod.esp
FormID = 0x000D62      ; local FormID of the reference
[Target]
Plugin = Skyrim.esm
FormID = 0x000014      ; the player
[Rules]
MaxItems = -1           ; -1 = no limit
Enchanted = -1          ; -1 any, 0 not enchanted, 1 enchanted only
SkipEquipped = 1
SkipHotkey = 1
IncludeFormTypes = Armor
IncludeKeywords = ...   ExcludeKeywords = ...   AddKeywords = ...
IncludeForms = 0x12EB7~Skyrim.esm   ExcludeForms = ...   AddForms = ...
IncludeNameContains = ...   ExcludeNameContains = ...   AddNameContains = ...
```

Exclude wins over everything. All Include conditions must match. An Add match lets an item through
even if Include failed. Quest items never move. For soul gems, `empty` / `filled` in
`IncludeNameContains` / `ExcludeNameContains` test the soul.

**Step mode (outfit swaps):** a subprofile that starts with `[Step1]` runs its steps one per frame.
Each step has its own `[Source]`, `[Target]`, optional `[Before]` / `[After]` with `Equip=true` /
`Unequip=true`, and `[BodyParts]` (`Head, Body, Hands, Feet, AllArmor, Shield, WeaponRight, WeaponLeft`).
The `[Rules]` of the first step apply to all steps. Example: `data/.../Profiles/outfittest`.

Debug logging: `Data\SKSE\Plugins\ItemMovingFrameworkNG.ini`, `[Debug]`, log in
`Documents\My Games\Skyrim Special Edition\SKSE\ItemMovingFrameworkNG.log`.

## Building

Requirements: [xmake](https://xmake.io) 3.x, Visual Studio 2022 (MSVC, C++23).

```bat
git clone -b ng https://github.com/alandtse/CommonLibVR.git lib/commonlibsse-ng
git clone https://github.com/powerof3/ClibUtil.git ClibUtil
git clone https://github.com/herumi/xbyak.git xbyak
xmake f -p windows -a x64 -m release --skyrim_se=y --skyrim_ae=y --skyrim_vr=n
xmake
```

The DLL is in `build/windows/x64/release/ItemMovingFrameworkNG.dll` and runs on SE 1.5.97 and AE 1.6.x.
For VR use `--skyrim_se=n --skyrim_ae=n --skyrim_vr=y`.

## Credits

CommonLibSSE-NG contributors (CharmedBaryon, alandtse and others), SKSE team, meh321 (Address Library),
powerof3 (ClibUtil), herumi (xbyak).

## License

GNU General Public License v3.0, see `LICENSE`. The plugin is built with CommonLibSSE-NG (GPL-3.0).
Copyright (C) 2026 lencevioX.
