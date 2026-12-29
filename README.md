# killanyone 1.4 for vodka-continued and Tequila

One native mod (`.asi`) for **VODKA** and **Tequila** (classic and native mode), for the Xbox Series build of GTA VI (`game_scarlett_master.exe`, version **1.0.2.1**). It combines three mods:

- **VI Weapons Anywhere 2.3:** draw, aim, fire and fight anywhere, kill any NPC, use guns in missions that lock them, and have shootouts with police inside buildings.
- **VI Cover 1.0:** take cover against walls indoors.
- **VI No Movement Restriction 1.0:** run and sprint indoors, with no forced slow walk.

## Install

1. Open the launcher (VODKA or Tequila), go to **Mods** and select **Open folder**. On Tequila this is the `mods` folder next to the main `tequila.exe`, not the `native` folder.
2. **Delete the separate mods if you have them:** `VI-WeaponsAnywhere`, `VI-Cover` and `VI-NoMovementRestriction` (the `.asi` and `.ini` of each).
3. Copy `killanyone.asi` into that `mods` folder. That is the only file you need.
4. Start the game.

If a separate mod is still installed, killanyone leaves that part to it and says so in the log.

## Optional mods

Both are in the `optional` folder of the download. Copy the files themselves into `mods`, not the folder.

- **Dismemberment** (`VI-Dismemberment.asi`): works next to killanyone. A hit on a limb or the head has a 25% chance to cut it off. It works on mission characters, story allies and the partner too; only the character you are playing keeps their limbs. To change that, set `chance` (0-100) in `VI-Dismemberment.ini`.
- **No Movement Restrictions only** (`NoMovementRestrictions.asi`): for people who only want to run and sprint indoors. Use it **instead of** killanyone, which already has it built in.

## Settings

**You don't need a settings file.** Everything recommended is built in and on.

If you want to change something, copy `killanyone.ini` from the `optional/Settings files` folder next to `killanyone.asi`. It has one section for each part, and `enabled = 0` in a section turns that whole part off. Settings you leave out keep their built-in value. Delete the file to go back to the built-in settings. The two optional mods work the same way with their own `.ini`.

Close the game before you change the file.

### `[WeaponsAnywhere]`

| Key | What it does |
| --- | --- |
| `fix1` | Weapon permission: guns can be picked and drawn anywhere |
| `fix2` | House no-fire volume |
| `fix3` | "May the player character attack this target" is always yes |
| `fix4` | Lock-on "protected target" flag |
| `fix5` | "May the player character equip this weapon" is yes for weapons she has, so drawing works in missions and inside |
| `fix6` | "Weapon not ready" flag |
| `fix7` | Shot-blocked check |
| `fix8` | Per-frame "player firing disabled" bit, so the trigger works inside |
| `fix9` | Story-protected NPCs can be killed (their health floor is skipped) |
| `fix10` | NPCs in no-weapon areas take damage |
| `fix11` | Mission weapon wheel is not greyed out |
| `fix12` | Inside buildings: the building's "no weapons" area rules don't apply to the player character |
| `fix15` | In a mission, the wheel may pick a gun the player character has |
| `fix16` | A mission's weapon list does not block the player character's guns |
| `fix17` | In a mission, the wheel may switch to a gun the player character has |
| `fix18` | A mission weapon zone does not block the player character's weapons (grey wheel) |
| `fix19` | A mission weapon zone does not put the player character's gun away |
| `fix20` | Mission weapon zone ped setting. Keep it at `2`: the other parts crash the game |
| `indoor_rules` | Inside buildings with "no weapons" rules, people and police react and fight as they do on the street. Melee and robbing work there too |
| `npc_rules` | Part of `indoor_rules`: also clears the rules the other characters in the building carry (`npc_rules_clear` lists them) |
| `cops_fire_inside` | Police and other gunmen inside keep their guns out and shoot instead of switching to melee |
| `fix24` | Mission NPCs take at least the gun's full damage from the player character's bullets |
| `mission_only` | `1`: fix 24 only acts on mission NPCs. `0`: on everyone |
| `kill_protected` | Bullets also hurt mission NPCs the game protects from the player character. `0` turns only this off. `2` also lifts two stricter protections and is untested |
| `npc_health` | What fix 24 counts as normal health (`150`). Higher means tough NPCs take more bullets |
| `headshot_kill` | A head shot always kills a mission NPC (part of fix 24) |
| `fix23` | Old melee experiment, not needed. Leave it at `0` |

`area_rules_clear` lists the area rules (0-95) fix 12 clears for the player character while she is in a building that has "no weapons" rules. `hit_log` and `task_log` write more details to the log for bug reports.

### `[NoMovementRestriction]`

| Setting | Default | What it does |
|---|---|---|
| `control_lock` | `1` | The "player control restricted" check always answers no |
| `area_rule` | `1` | A building's "no movement" rule (31) is ignored in the player character's restriction check |
| `area_rules` | `1,5,6,9,10,14,22,23,31,55,56,62,74` | Building area rules the player character ignores (31 = no movement, 74 = walk only) |
| `sprint_indoors` | `1` | Keeps `PCF_CanSprintInInterior` on for the player character |
| `run_in_shops` | `1` | Keeps `PCF_EnableShopSpeedRestrictions` off for the player character |

### `[Cover]`

| Setting | What it does |
|---|---|
| `nearest_cover` | Nearest wall on her own floor, at the point in front of her |
| `keep_candidates` | Indoor cover spots are not marked as unusable |
| `force_pick` | The cover spot chooser ignores the "unusable" mark |
| `score_all` | Indoor cover spots get scored |
| `ignore_entry_block` | Entering cover ignores the blocked-path test |
| `module_accepts` | The cover system keeps an indoor cover request |
| `pick_enclosed` | "Enclosed" cover spots can be picked |
| `keep_edges` | The wall piece next to the chosen spot is kept |
| `no_full_exposure` | Indoor spots are covered on the wall side |
| `keep_searching` | Her cover handling keeps running while it waits for an indoor spot |

## Known issues

- **Friendly mission characters can die** from the player character's bullets, and killing someone the story needs could break a mission. Save first, or set `kill_protected = 0` and `fix24 = 0`.
- In **some missions** the player character can draw a gun but not aim or shoot. In a few missions she can't draw at all.
- **A few walls refuse cover**, for example a wall next to a door. She walks to one end of the wall and stands there instead.
- The indoor cover fixes apply to every character, so NPCs can use indoor cover too.
- Starting a gunfight **outside** a club locks its doors. That is the game's own behaviour.
- Keep `fix20 = 2`. Its other parts crash the game.

## Log

`killanyone.log` is written next to the mod and starts fresh at each game start. Each line is marked `[weapons]`, `[cover]` or `[movement]`. Include it when you report a problem. For problems with damage or police, set `hit_log = 1` and `task_log = 1` first.

## Virus scanners

Some scanners may flag the mod. It changes the game's code in memory while the game runs, and the file is new and unsigned, which scanners distrust. It has no network code, starts no programs and reads no keys. It only writes its log file next to the mod. The full source is in `src`, so you can check it and build it yourself.

## How it works

On VODKA and Tequila classic, the mod waits for the game to appear in memory. In Tequila native, the program itself is the game, so the mod makes its changes while it is being loaded. Either way it first checks that the game is build 1.0.2.1. It only changes code that is still the original, so another game build is left alone.

## Build from source

Needs `clang`, `lld-link`, `llvm-dlltool`, `nasm` and `python3` (no Windows SDK or C runtime). Run `src/build.sh`. It also builds `NoMovementRestrictions.asi`. `src/killanyone.c` starts the three parts, which are in `src/weapons`, `src/cover` and `src/movement`.

## Credits

- **[VI-Patch](https://github.com/ZiZc3/VI-Patch)** by ZiZc3: the original PS5 "Weapons anywhere" and "Dismemberment" patches that the weapons part and the optional Dismemberment mod are ported from
- **[Sprint Indoors & Hotel Fast Travel](https://gitlab.com/Derksniff/gta6-sprint-indoors-hotel-fast-travel)** by Derksniff: the idea of using the game's ped config flags to sprint indoors and run in shops, used in the movement part
- **[vodka-continued](https://codefloe.com/ClemEsBot1/vodka-continued)** and its contributors: the Xbox Series compatibility layer that loads the mod
- **[Tequila](https://github.com/recompdev/tequila)** and its contributors: the NVIDIA RTX layer with a native mode. Its source showed how native mode loads mods
