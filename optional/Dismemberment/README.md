# VI Dismemberment for VODKA

A native mod (`.asi`) for VODKA, the Xbox Series compatibility layer, that brings VI-Patch's **Gore > Dismemberment** (with **Gore dead bodies** and **Explosion dismemberment**) to the Xbox Series build of GTA VI (`game_scarlett_master.exe`, version **1.0.2.1**). It works alone or next to VI Weapons Anywhere.

- Shots take off limbs and heads at the chance you set (default 25 %).
- Whole arms and legs can come off, not only hands and lower legs.
- Story-protected NPCs lose limbs like everyone else.
- Friendly mission characters, story allies and the partner lose limbs too. Only the character you are playing keeps theirs.
- Dead bodies can still be dismembered after the game's 10 s limit.
- Explosions take off the whole limb chain.

## Install

1. In the VODKA launcher, open **Mods** and select **Open folder**.
2. Copy `VI-Dismemberment.asi` into that `mods` folder. It works without an `.ini`; to change a setting, add `VI-Dismemberment.ini` from `Settings files` next to it.
3. Return to the launcher to refresh the list, then start the game.

To uninstall, delete both files (or turn the mod off in **Mods**). Close the game before you switch mods on or off.

## Options

| Key | What it does |
| --- | --- |
| `chance` | Bullet cut chance in % (0-100) for limb and head hits from a real weapon. `0` keeps the game's own chance. Bleeding and fall damage always keep the game's chance, so downed NPCs don't lose their head while bleeding |
| `whole_limbs` | Whole arms and legs can come off |
| `protected_npcs` | Story-protected NPCs lose limbs too |
| `mission_npcs` | Friendly mission characters, story allies and the partner lose limbs too. The character you are playing never does |
| `dead_bodies` | Dead bodies can be dismembered any time after death |
| `explosions` | Explosions take off the whole limb chain |

`enabled = 0` turns the whole mod off. Without the ini, every part is on and the chance is 25 %.

## Known issues

- The game itself never cuts the two lead characters, so the partner may look odd with a limb missing.
- Some characters carry the game's own `NoGoreDamage` tag. The mod leaves that alone, so they keep their limbs.

## How it works

The mod waits for the game image in memory, checks that it is build 1.0.2.1 and that every byte it is going to change is the original, and only then patches. Each start writes `VI-Dismemberment.log` beside the mod.

| Part | PS5 (VI-Patch) | Xbox |
| --- | --- | --- |
| Bullet cut chance | roll 0x50F36D2 | roll 0x26D89A9 in the bullet gore handler 0x26D7BA0 (cave: chance = max(game, setting) for weapon hits) |
| Whole arm / leg | 0x50F3BB8 | upper-arm / thigh bone mask store 0x26D8BD1 skipped |
| Protected NPCs | 0x50F23A9 | 'lowest injury level < 5' test 0x26D8071 |
| Mission characters, allies, partner | - | tests 0x26D7FB3 / 0x26D7FC9 in the bullet gore handler and 0x33A9685 before a limb is cut |
| Dead bodies | 0x603702E | 10 s limit in 'can this ped be dismembered' 0x33AB0B0 |
| Explosions | 0x5D7A657 | limb chain roll 0x3BB65DF |

## Build from source

Needs `clang`, `lld-link`, `llvm-dlltool`, `nasm` and `python3`:

```sh
cd src
./build.sh
```

## Credits

- **[VI-Patch](https://github.com/ZiZc3/VI-Patch)** by ZiZc3: the original PS5 "Dismemberment" patches this mod is ported from
- **[VODKA](https://github.com/skuza-oss/vodka)** and its contributors: the Xbox Series compatibility layer that loads the mod
