# VI No Movement Restriction 1.0

A native mod (`.asi`) for VODKA that lets the player character move inside buildings the way they do outside: **run and sprint indoors**, no forced slow walk, and no scripted control lock. It's for the Xbox Series build of GTA VI (`game_scarlett_master.exe`, version **1.0.2.1**). Use it on its own or next to Dismemberment. You do not need it with killanyone, which has it built in.

## Install

1. Open the VODKA launcher and go to **Mods** > **Open folder**.
2. Copy `NoMovementRestrictions.asi` into that folder. It works without an `.ini`.
3. Start the game.

To remove the mod, delete both files. Everything is on by default.

## What it changes

- **Running indoors.** Buildings switch on area rules that force the player character to walk. The mod answers "no" to those rules for the player character only. NPCs keep them.
- **Sprinting indoors.** The mod keeps the game's own `PCF_CanSprintInInterior` flag on for the player character.
- **Running in shops.** The mod keeps the game's `PCF_EnableShopSpeedRestrictions` flag off for the player character.
- **No scripted control lock.** The game's "player control restricted" check always answers no.

## Known limits

- **Cover indoors** works only where the game has placed cover spots, such as windows. Ordinary indoor walls have no cover spots, so you can't take cover against them. The killanyone mod adds indoor cover.
- Only game version 1.0.2.1 is supported. On any other version the mod checks the game's code first, changes nothing, and says so in the log.

## Settings

You do not need a settings file. To change something, add `NoMovementRestrictions.ini` from `Settings files` next to the mod (1 = on, 0 = off):

| Setting | Default | What it does |
|---|---|---|
| `enabled` | `1` | Master switch for the whole mod |
| `control_lock` | `1` | The "player control restricted" check always answers no |
| `area_rule` | `1` | A building's "no movement" rule (31) is ignored in the player character's restriction check |
| `area_rules` | `1,5,6,9,10,14,22,23,31,55,56,62,74` | Building area rules the player character ignores (31 = no movement, 74 = walk only) |
| `sprint_indoors` | `1` | Keeps `PCF_CanSprintInInterior` on for the player character |
| `run_in_shops` | `1` | Keeps `PCF_EnableShopSpeedRestrictions` off for the player character |

Keep comments on their own lines. A comment after a value is read as part of the value.

## Log

`NoMovementRestrictions.log` (next to the mod) lists each part as on or off. For the first 20 minutes it also adds a line once a minute, counting how often the mod has had to act.

## How it works

The mod waits for the game image to appear in memory and checks every byte it's going to change before it patches anything:

| Part | Where | Change |
|---|---|---|
| Control lock | `0xEA540` | Always returns no |
| No-movement rule | `0xEA4A2` | The rule-31 branch in the player character's restriction check is skipped |
| Area rules | `0x4F68BD0` (hook) | Answers no for the player character for the listed rules |
| Ped config flags | flags component `0x4EF6280` | Flag 535 kept set, flag 507 kept clear, checked 4 times a second |

The flag IDs come from the game's own `ePedScriptConfigFlags` table, which stores the names as hashes. The idea of using these flags comes from the *Sprint Indoors & Hotel Fast Travel* mod.

The source is in the killanyone download, in `src/movement`.

## Changes since the test builds

- Added sprint indoors and running in shops, using ped config flags.
- Removed all test and logging code from the test builds (captures, F11 modes, traces) and the experimental parts that didn't help with cover.

## Credits

- **[Sprint Indoors & Hotel Fast Travel](https://gitlab.com/Derksniff/gta6-sprint-indoors-hotel-fast-travel)** by Derksniff: the idea of using the game's ped config flags to sprint indoors and run in shops
- **[VODKA](https://github.com/skuza-oss/vodka)** and its contributors: the Xbox Series compatibility layer that loads the mod
