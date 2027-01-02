# killanyone for vodka-continued and Tequila

One native mod (`.asi`) for **Vodka Continued** and **Tequila** (classic and native mode), for the Xbox Series build of GTA VI (`game_scarlett_master.exe`, version **1.0.2.1**). It combines four mods:

- **VI Weapons Anywhere 2.3:** draw, aim, fire and fight anywhere, kill any NPC, use guns in missions that lock them, and have shootouts with police inside buildings.
- **VI Cover 1.0:** take cover against walls indoors.
- **VI No Movement Restriction 1.0:** run and sprint indoors, with no forced slow walk.
- **VI Free Cutscene:** stay in control during cutscenes (F3), no invisible walls, and people in cutscenes can be killed, taunted and robbed.

It also lets Lucia and Jason taunt and fight each other, makes people in clubs react to you, lets you break open or pick locked doors, and makes police keep their guns out when they follow you inside.

## Cutscenes

**Press F3** to turn free cutscenes on, and F3 again to turn them off. A high tone means on, a low tone means off. While it is on you keep control in cutscenes and when a mission takes it away: walk, drive, fight, move the camera, with the normal HUD and the weapon wheel. F4 switches between first and third person during a scene. To skip a cutscene, turn it off first. To have it always on, set `always_on = 1` under `[Scenes]` in `killanyone.ini`. To use another key, set `key` there (`key = 5` is F5). F6 is not a good choice: the loader uses it to show the mouse pointer.

While you are free in a cutscene you still hear the people in it. Their voices get softer when you walk away and are gone at about 25 metres. Your own character's lines in the cutscene are silent. Most cutscenes have one sound for everybody's dialog, so as soon as you hit, taunt, provoke, rob or kill one of them, the rest of the cutscene's dialog is silent. Everyone can still shout, answer and fight as usual. `mute_scene_audio = 2` in the settings file silences the whole cutscene, and `0` keeps all of its sound on.

These work all the time, without F3:

- Missions do not slow the player character down.
- No invisible walls: the zones the player character may not walk into, such as at stairs in missions and in clubs.
- People in cutscenes can be hurt and killed with bullets, blows, fire and explosions.
- Hold L2 (LT) at somebody in a cutscene, or while a mission slows you down, for a moment: he leaves the scene and can be taunted, provoked and robbed like anyone else.

During a real cutscene you need F3 for that, because without it the player character is part of the scene.

## Lucia and Jason: taunt and fight

- **Hit your partner:** stand close and punch, like with anyone else. Your partner takes the hit.
- **Taunt your partner:** hold L2 (LT) and press the melee button. Your partner answers.
- **Provoke your partner:** after a taunt the button says **Provoke**. Press it within a minute and your partner starts to fight you. The fight mode lasts about a minute.

Your partner's hits hurt you. It works with either of them as the player character. To turn this off, set `hit_friends = 0` in `killanyone.ini`.

## People in clubs

People who sit, dance or watch in a club used to ignore you. Now you can punch, rob, taunt and provoke them like people on the street. They react to gunfire, and they stay down when you shoot them. This includes dancers and others that a script keeps in an animation. Someone who is stuck in their animation can take a few seconds to react.

This is part of `hit_friends` too, and it needs `indoor_rules = 1`.

## Doors

- **Locked doors stay locked, but you can get through them.** Go up to one and use **Break Open**, or **Use Snap Gun** if you have a snap gun. Some doors offer only one of the two.
- A door that can't be broken or picked is simply unlocked.
- Doors that are normally open don't lock because you are wanted or fired a gun.

To change this, set `open_locked_doors` in `killanyone.ini`: `3` is the default, `2` keeps every door open, `1` opens locked doors only while you are wanted or in the minute after you aim or fire, and `0` leaves locked doors as the game makes them.

## Install

1. Open the launcher (Vodka Continued or Tequila), go to **Mods** and select **Open folder**. On Tequila this is the `mods` folder next to the main `tequila.exe`, not the `native` folder.
2. **Delete the separate mods if you have them:** `VI-WeaponsAnywhere`, `VI-Cover`, `VI-NoMovementRestriction` and `VI-FreeCutscene` (the `.asi` and `.ini` of each).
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
| `fix10` | NPCs in no-weapon areas take damage, and punches reach people in every part of a club |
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
| `cops_fire_inside` | Police and other gunmen keep their guns out when they go inside and shoot instead of switching to melee |
| `fix24` | Mission NPCs take at least the gun's full damage from the player character's bullets |
| `mission_only` | `1`: fix 24 only acts on mission NPCs. `0`: on everyone |
| `kill_protected` | Bullets also hurt mission NPCs the game protects from the player character. `0` turns only this off. `2` also lifts two stricter protections and is untested |
| `npc_health` | What fix 24 counts as normal health (`150`). Higher means tough NPCs take more bullets |
| `headshot_kill` | A head shot always kills a mission NPC (part of fix 24) |
| `hit_friends` | The player character and the partner can hit, taunt and provoke each other. People in clubs can be hit, taunted and provoked too, react to gunfire and stay down when shot |
| `doors_stay_open` | Doors that are normally open don't lock because you are wanted or fired a gun |
| `open_locked_doors` | Doors that are normally locked. `3`: they can be broken open or picked with the snap gun. `2`: every door is always open. `1`: they open while you are wanted or in the minute after you aim or fire. `0`: as the game makes them. Needs `doors_stay_open` |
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

### `[Scenes]`

| Setting | Default | What it does |
|---|---|---|
| `always_on` | `0` | `1`: free during cutscenes from the start. F3 still turns it off and on |
| `key` | `3` | The key, as a number: `3` is F3, `5` is F5. Don't use `4` (view) or `6` (the loader's mouse pointer) |
| `beep` | `1` | A short tone when you press the key |
| `mute_scene_audio` | `1` | `1`: while you are free you hear the people still in the scene, softer with the distance. `2`: the whole cutscene is silent. `0`: all of its sound stays on |
| `no_mission_limits` | `1` | Missions do not slow the player character down or force a way of walking |
| `no_invisible_walls` | `1` | Zones the player character may not walk into don't count |
| `kill_in_scenes` | `1` | People in cutscenes can be hurt and killed |
| `taunt_in_scenes` | `1` | People in cutscenes can be taunted, provoked and robbed |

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

- **Killing or provoking someone in a cutscene can break the mission.** Save first. If a mission gets stuck, turn free cutscenes off with F3 or load the save.
- Someone you provoke in a cutscene can run away instead of fighting, like people on the street.
- **Friendly mission characters can die** from the player character's bullets, and killing someone the story needs could break a mission. Save first, or set `kill_protected = 0` and `fix24 = 0`.
- In **some missions** the player character can draw a gun but not aim or shoot. In a few missions she can't draw at all.
- **A few walls refuse cover**, for example a wall next to a door. She walks to one end of the wall and stands there instead.
- The indoor cover fixes apply to every character, so NPCs can use indoor cover too.
- The door settings apply to every door the game loads. If a mission needs a door to stay shut and something goes wrong there, set `open_locked_doors = 0`.
- In clubs, someone in the middle of an animation can take a few seconds to react.
- Your partner has only a few lines for answering a taunt, so they repeat.
- Don't provoke your partner during a mission. If one of you dies, the mission can fail.
- Keep `fix20 = 2`. Its other parts crash the game.

## Log

`killanyone.log` is written next to the mod and starts fresh at each game start. Each line is marked `[weapons]`, `[cover]`, `[movement]` or `[scenes]`. Include it when you report a problem. For problems with damage or police, set `hit_log = 1` and `task_log = 1` first.

## Virus scanners

Some scanners may flag the mod. It changes the game's code in memory while the game runs, and the file is new and unsigned, which scanners distrust. It has no network code and starts no programs. The only keys it looks at are F4 and the free cutscene key (F3). It only writes its log file next to the mod. The full source is in `src`, so you can check it and build it yourself.

## How it works

On Vodka Continued and Tequila classic, the mod waits for the game to appear in memory. In Tequila native, the program itself is the game, so the mod makes its changes while it is being loaded. Either way it first checks that the game is build 1.0.2.1. It only changes code that is still the original, so another game build is left alone.

## Build from source

Needs `clang`, `lld-link`, `llvm-dlltool`, `nasm` and `python3` (no Windows SDK or C runtime). Run `src/build.sh`. It also builds `NoMovementRestrictions.asi`. `src/killanyone.c` starts the four parts, which are in `src/weapons`, `src/cover`, `src/movement` and `src/scenes`.

## Credits

- **[VI-Patch](https://github.com/ZiZc3/VI-Patch)** by ZiZc3: the original PS5 "Weapons anywhere" and "Dismemberment" patches that the weapons part and the optional Dismemberment mod are ported from
- **[Sprint Indoors & Hotel Fast Travel](https://gitlab.com/Derksniff/gta6-sprint-indoors-hotel-fast-travel)** by Derksniff: the idea of using the game's ped config flags to sprint indoors and run in shops, used in the movement part
- **[Vodka Continued](https://codefloe.com/ClemEsBot1/vodka-continued)** by ClemEsBot1 and its contributors: the maintained version of VODKA that loads the mod
- **VODKA** by skuza and its contributors: the original Xbox Series compatibility layer, now shut down
- **[Tequila](https://github.com/recompdev/tequila)** and its contributors: the NVIDIA RTX layer with a native mode. Its source showed how native mode loads mods
