# Cartographer table reference

> Every column of every table, with its default and an example. New here? Start with [first-map.md](first-map.md).
> A working copy of each table is in [`plugins/cartographer/examples/first-map/`](../../plugins/cartographer/examples/first-map/).

All tables are tab-separated `.txt` files with a header row (save from a spreadsheet as "Text (Tab delimited)", or edit in
any text editor). They live in the mod's `<Mod>.mpq\data\global\excel\d2rloader\cartographer\` folder.

What the plugin reads, and what takes effect in game today:

| File | Read today? | Applied in game today? |
|---|---|---|
| `maps.txt` | Yes. Checked row by row when the game starts and again by `cartographer check`. | `Name`, `Item`, `MinCharLevel`, `Tileset`, `Shape`, `Size`, `Boss` and `EventChance` act; a Cave, Crypt, Ice, Durance, Arcane, Dungeon, Jail, Lair, KurastSewer, Barracks, Harem, Basement, Sewer, Catacombs, Tombs, Spider or Temple map opens the installed Maze level of its tileset, a Jungle, Snow or Siege map the Outdoor, OutdoorSnow or OutdoorSiege level. `Monsters` is written into the map's level when it opens and the listed monsters filled the map in game; `Level`, `Density` and `Uniques` are written the same way (experimental, their effect not measured). `Champions` is checked, then never applied: the game has no setting for it, and a value above 0 is logged as not applied. |
| `cartographer.txt` | Yes, checked the same way. | All settings are used (see below). |
| `slots.txt` | Yes. Written by `tools\install.ps1` (the `Maze`, `MazeCrypt`, `MazeIce`, `MazeDurance`, `MazeArcane`, `MazeDungeon`, `MazeJail`, `MazeLair`, `MazeKurastSewer`, `MazeBarracks`, `MazeHarem`, `MazeBasement`, `MazeSewer`, `MazeCatacombs`, `MazeSpider`, `MazeTemple`, `Outdoor` and `OutdoorSnow` rows); you do not edit it. | Yes: it names the level the portal opens. |
| `shapes.txt`, `mapevents.txt` | Yes, each is optional. Checked row by row like `maps.txt`; a bad row is skipped and reported. | `shapes.txt`: yes, a map's `Shape` can name a row and the layout is built from it exactly like a built-in shape (unit tested; not verified in game). `mapevents.txt`: yes, a map's event is drawn from it by `Weight` when the map opens (Boss, Horde, Ambush, Shrine and Treasure were seen in game; see testing.md). |
| `tilesets.txt` | Not yet. | No. A file you add now is ignored. |

Where a column below says what a map "gets" or "places", that is the plan the column is checked against, not yet what
happens in game.

Nothing in this plugin has been run in a game yet. This page is checked against the code and the unit tests only.

General rules for every table:

- Column names ignore case and can be in any order. A column the plugin does not know is ignored (`maps.txt` and `mapevents.txt` say so in the report).
- Blank lines are skipped. A leading byte order mark (what some editors add) is fine.
- Text is UTF-8, in game and in the installer. A file that is not valid UTF-8 is read as Latin-1 (what an editor's "ANSI" save gives) and converted, with one note in the log and `check`; characters outside Latin-1 need UTF-8. A Boss `Name` gives the same key and the same shown name either way.
- Each cell is trimmed of spaces at both ends.
- An empty optional file (`shapes.txt`, `mapevents.txt`, `cartographer.txt`) is the same as no file: `check` shows a note.
- A column named twice in the header of `maps.txt`, `mapevents.txt` or `shapes.txt` is an error, but the file still loads and only the first one is used. (`cartographer.txt` is not checked for this.)
- Words that are Cartographer's own (tileset, shape, size, target, kind) ignore case.
- The old `maps.txt` column `Difficulty` is no longer used. A table that still has it loads, and `cartographer check` notes that the column is ignored.
- Names from the game's own tables (monster `Id`, superunique name, stat names) must match exactly, capital letters included. Item codes ignore case. The check suggests the right spelling.
- A blank cell or a missing optional column takes the default.
- In `mapevents.txt`, a message about a `Weight`, `Count` or `Waves` past 2,147,483,647 (or below -2,147,483,648) adds "(you typed N)".
- A bad row is skipped and named in `cartographer-report.txt` (and by `cartographer check`); the other rows still load.

## maps.txt (required)

One row per map. The header row must have `Name`, `Tileset`, `Shape` and `Item`; without one of them the whole file is refused.

| Column | Required | What to put | Default | Example |
|---|---|---|---|---|
| `Name` | yes | The map's name, used by `cartographer open` and in the message "Cartographer: <Name> is open." when the portal opens. Unique across maps, ignoring case | none | Shorelines |
| `Tileset` | yes | A tileset name. `Cave`, `Crypt`, `Lava` (River of Flame), `Ice` (Ice caves) and `Durance` (Durance of Hate), `Arcane` (Arcane Sanctuary), `Dungeon` (Act 3 Dungeon) `Jail` (Act 1 Jail), `Lair` (Act 2 Maggot Lair), `KurastSewer` (Act 3 Kurast Sewers), `Barracks` (Act 1 Barracks), `Harem` (Act 2 Harem), `Basement` (Act 2 Palace Cellar) `Sewer` (Act 2 Sewers), `Catacombs` (Act 1 Catacombs), `Tombs` (Act 2 Tombs), `Spider` (Act 3 Spider Cavern) and `Temple` (Act 5 Nihlathak Temples) are built (each opens through its own level, `Maze`, `MazeCrypt`, `MazeLava`, `MazeIce`, `MazeDurance`, `MazeArcane`, `MazeDungeon`, `MazeJail`, `MazeLair`, `MazeKurastSewer`, `MazeBarracks`, `MazeHarem`, `MazeBasement`, `MazeSewer`, `MazeCatacombs`, `MazeTombs`, `MazeSpider` and `MazeTemple`), and `Jungle`, `Snow`, `Siege`, `Mesa`, `Desert`, `Wilderness` and `Kurast` (the Burbs district of Act 3; always built; outdoor maps have no setting). | none | Cave |
| `Shape` | yes (the column); the cell may be blank for `Snow`, `Siege`, `Mesa`, `Desert`, `Wilderness` and `Kurast` | `Corridor`, `Winding`, `Branching`, `Loop`, `Sprawl` or `Open`, or the `Name` of a row in `shapes.txt` (matched ignoring case). `Snow`, `Siege`, `Mesa`, `Desert`, `Wilderness` and `Kurast` ignore Shape, so leave the cell blank there (`Open` is still refused for Snow); every other tileset needs one. | none | Corridor |
| `Size` | no | `Small`, `Medium`, `Large` or `ExtraLarge`. `Harem`, `Basement`, `Spider` and `Temple` maps ignore it (and `Shape`): they are always one ring of four rooms, and the loader notes that on the console and in the log | Large | ExtraLarge |
| `Level` | no | Monster level in the map, 1 to 255 (written into the map's level when it opens; experimental) | 85 | 90 |
| `Item` | yes | Item code that opens this map, and only this map. Up to 4 characters. Unique across maps. The item must be in your mod's `misc.txt` with item spell 16 (`pSpell`) and type `cmap` (see [Map item type](#map-item-type-itemtypestxt)): the plugin ships no items | none | `t20` |
| `Boss` | no | The `Name` of an entry in `bosses.txt` (ignoring case). A vanilla boss or monster, or a name not in `bosses.txt`, is refused with a message and the map opens without a Boss | no boss | `Shoreline Warden` |
| `Monsters` | no | Up to 13 monstats `Id`s, separated by commas (no empty entries; case must match; written into the map's level when it opens; the listed monsters filled the map in game) | the tileset's own monsters | `quillrat1,zombie1` |
| `MinCharLevel` | no | Character level needed, 1 to 99 | 1 | 80 |
| `EventChance` | no | Percent chance of an event, 0 to 100 | the `cartographer.txt` value (20) | 25 |
| `Density` | no | Percent more monsters than the tileset's normal, 0 and up (no cap; the result is cut at the game's 32-bit limit; scales the level's own density; experimental; adds nothing on a level whose density is 0) | 0 | 50 |
| `Champions` | no | Percent more champion packs, 0 and up (checked only; never applied, the game has no setting for it) | 0 | 50 |
| `Uniques` | no | Percent more unique packs over the whole map, 0 and up: the level's `MonUMax` raised by that percent (stops at 255) is the map's total, and the plugin gives it out with the rooms the game activates, not counting the filler-ring rooms of a maze tileset (MonUMin is 0 and MonUMax grows with the share of rooms done while a room is populated), so uniques keep spawning to the far end. The game makes about 6 percent of packs unique, so a total above that share of the map's packs (about 73 on an ExtraLarge Cave at `Density` 100, measured without the pace) is not reached; `Density` raises it. Experimental; not paced when `Uniques` is 0; no effect on a level whose `MonUMax` is 0 | 0 | 25 |
| `Brightness` | no | Percent, 10 to 400 (HD only): lower is darker, higher is brighter, 100 is the tileset's look. The look is per map: maps on one tileset share one level, so the plugin applies the map's value while the player is in it, and the game's own look is back outside it. Only the host (or a single-player game) sees it; a TCP/IP client does not. Blank keeps the tileset's look. A value outside the range or not a whole number is reported in the console and the log and treated as blank | tileset's own | 150 |
| `Warmth` | no | Percent, 25 to 400 (HD only): it sets the strength of the light around the player, not the colour: above 100 is a dimmer light around the player, below 100 a stronger one, 100 is the tileset's look. It divides the player light power (component +0x40) by Warmth/100, and the result is kept between 1000 and 20000 (the range checked in game), so a high Warmth stops having an effect: on the cave tileset (power 2125) everything above about 212 looks the same. For a warmer or cooler colour use `TintR`, `TintG` and `TintB`. Same rules as `Brightness` | tileset's own | 150 |
| `TintR`, `TintG`, `TintB` | no | Percent, 0 to 200 (HD only): the light colour is multiplied by this per channel, 100 keeps it, 0 removes the channel (`100`, `20`, `20` is a red light, `20`, `20`, `100` a blue one). It tints what the level's directional lights light (characters, monsters, items and other lit models) and darkens the scene a little; it does not recolour the baked tile lighting, the glow of light sources (torches, portals, spells), the sky or fog, or the colour grade, so a tinted cave floor stays mostly its own brown. Per map like `Brightness`; same rules (host only, blank keeps the tileset's look, a bad cell is reported and treated as blank). Applies to maps only, not arenas | tileset's own | `100` / `20` / `20` |
| `Hue`, `Saturation` | no | Hue turns the map's colours round the colour wheel, in degrees, -360 to 360 (`120` turns red to green); Saturation is a percent, 0 to 300 (`0` is grey, `50` is washed out, `200` is vivid), 100 keeps the colours (HD only). The brightness of the picture is kept. They replace the game's colour grade while the player is in the map, so they act on everything on screen except the HUD. Per map like `Brightness`; same rules (host only, blank keeps the tileset's look, a bad cell is reported and treated as blank). Applies to maps only, not arenas. Off in the legacy (G key) look, and a few tilesets whose own look has a colour grade (Kurast by day) lose that grade while they are set. If a part of the game cannot be found, only these two columns turn off, with a warning in the log | 0 / 100 | `120` / `100` |

Smallest map: `Name`, `Tileset`, `Shape` and `Item` filled in.

A row is refused with a message, and skipped, when:

- `Name` is empty or already used;
- `Tileset` is empty, unknown or not built yet;
- `Shape` or `Size` is not one of the words above;
- `Shape` is `Open` (or a `shapes.txt` shape based on it) and `Tileset` is `Snow`: Snow is lines of fence pieces, with no rooms to join, and takes no Shape;
- a number is not a whole number in its range;
- `Item` is empty, longer than 4 characters, not an item in `misc.txt`, `weapons.txt` or `armor.txt`, an item without item spell 16, or an item another map already uses;
- a `Monsters` entry is not in the game's tables, or `Monsters` has more than 10 entries.

A `Boss` that is not a `bosses.txt` entry is also an error, but only the Boss is dropped: the map still loads.

Each name check is skipped only when the game table it needs cannot be read, and the report says so: `Monsters` needs `monstats` (a `Boss` is checked against `bosses.txt`, and against `monstats` and `superuniques` to name a vanilla boss), and `Item` needs the item tables. The spell-16 check needs `misc.txt` with a `pSpell` column; without it the check is skipped, and an item without spell 16 simply never opens its map.

A map opens only in Hell, in Harrogath, for a character of at least `MinCharLevel`, once per game. This is what acts in game today. A refused map stays in the inventory and a sentence says why. Planned, not built yet: a maze map has an entrance and no exit, the player arrives through the portal, and the boss and the event room are at the far end of the path.

## Map item type (itemtypes.txt)

Not a Cartographer table: one row `tools\install.ps1` appends to the mod's `itemtypes.txt` (never changing an existing row), and a modder without the installer adds by hand. Every map item in `misc.txt` has `type` `cmap` and `belt` 0. Set `spellicon` to -1 as well (a blank cell reads as 0): the game starts the Scroll of Identify cursor for a value of 0 to 9, and `cartographer check` notes a map item row that still has one. As a safety net the plugin also sets it to -1 in memory for the map items your Maps table names (not tested in game).

| Column | Value | Why |
|---|---|---|
| `ItemType`, `Code` | `Map`, `cmap` | The game names an item of type `scro` or `book` after its item spell (a spell-16 item would read "Scroll of Town Portal"), so a map item needs a type of its own. A row with code `cmap` that is not this one stops the installer. |
| `Equiv1` | `misc` | The parent of `herb`, `scro`, `key` and `elix`: plain miscellaneous. `scro`, `book` or a potion type would make it a scroll (a Town Portal scroll) or a potion (belt). |
| `Equiv2`, `Shoots`, `Quiver`, `BodyLoc1`, `BodyLoc2` | empty | Not wearable, not ammunition. |
| `Rare`, `Magic`, `Normal` | `1`, `0`, `0` | Rare on, Magic and Normal off. A plugin hook turns a magic roll into normal; forced and existing magic maps stay magic (see Map item rarity and modifiers). |
| `Repair`, `Body`, `Throwable`, `Reload`, `ReEquip`, `AutoStack`, `Beltable` | 0 | Not throwable, not beltable, no auto-stack. |
| `StorePage` | `misc` (as `herb`) | Only names the vendor tab the item shows on, for example when a player sells it to an NPC. Vendors do not stock the item because the `misc.txt` vendor columns are blank, not because of this column. |
| everything else | as `herb` | `herb` is a vanilla non-quest miscellaneous type. |

## Map level on the item (itemstatcost.txt, properties.txt, cubemain.txt)

Every new map item carries its own map level as a stat: the plugin gives it the `maps.txt` Level when the game makes the item (checked in game: `cheat spawn`; a `testtreasure` monster drop was stamped per the log, hover not seen; vendor, chest and gamble maps not checked), and the item shows `Area Level: N` as the first line of its properties, above any affix. A cube recipe can raise it, and a map a recipe makes carries it too. `tools\install.ps1` adds two rows (never changing an existing one); a modder without the installer adds them by hand.

| File | Row | Notes |
|---|---|---|
| `itemstatcost.txt` | `cartographer_map_level` | A copy of `item_maxhp_percent` with 9 save bits (0 to 511), unsigned, no op, `descfunc` 19, `descstrpos` and `descstrneg` `cartographer:map_level_stat` (the plugin registers the text `Area Level: %d`). The stat id is the row number, so the row goes last. |
| `properties.txt` | `map-level` | A copy of `str` with `stat1` `cartographer_map_level`, so `cubemain.txt` can write `map-level` in a `mod` column. |

- **First line:** the line's place comes from `descpriority` on the `cartographer_map_level` row (255, above every vanilla stat and above the monster stats at 250); the game sorts a tooltip by it, so nothing in the plugin places the line. Do not give another stat a higher priority if you want the level to stay first.
- **Given at creation:** the plugin sets the stat on the item the game is making, from the `Level` of the `maps.txt` row whose `Item` is that item (cut to 1 to 255), unless the item already carries one. A `map-level` property on an affix or unique replaces that value, it does not add to it: a unique with `map-level 95` on a Level 85 map has Level 95 (checked in game on a unique made by `cheat spawn`: the stat read 95 in the log, but the item was unidentified so the hover was not seen; a magic or rare affix was not checked). No `itemstatcost.txt` row or no `maps.txt` row for the item: nothing is set. It needs `compactsave` 0 on the map's `misc.txt` row (with 1 the item keeps no stats, so no line and no level); `cartographer check` notes such rows.
- **Not covered:** maps that already exist (a save, a stash) are not given the stat; they show no line and open at their `maps.txt` Level. Cube outputs are stamped after the recipe. Vendor, chest and gamble maps were not checked.
- **Fallback:** a map item without the stat, with a value under 1 or with a layer uses the `maps.txt` Level. A value over 255 is cut to 255. The log line `map level N (...)` says which one applied.
- **Where it is read:** the item-use hook, from the item's stat list (the stat is taken out before the rest are used as modifiers). `cartographer open` has no item and uses the `maps.txt` Level.
- **Rarity and modifiers** are in the next section; this stat is only the level.

Example recipe, one `cubemain.txt` row (columns not named are empty):

| Column | Value |
|---|---|
| `description` | `Map + Town Portal scroll: +10 map level` |
| `enabled`, `version` | `1`, `100` |
| `numinputs` | `2` |
| `input 1`, `input 2` | the map's `misc.txt` code (for example `t20`), `tsc` |
| `output` | `usetype,nor,mod` |
| `mod 1`, `mod 1 chance`, `mod 1 min`, `mod 1 max` | `map-level`, `100`, `10`, `10` |

**On a map item.** The plugin sets the stat when a recipe's output keeps the map: use `usetype,nor,mod` (or `t22,mod`, a fixed map) rather than `useitem,mod`, which rebuilds a misc item as a Hand Axe. The level is added to the map's own stat, so transmuting the same map again adds again (10, then 20). The result is cut to 1 to 511, but a map opens at level 255 at most. A recipe adds to the map's level (a fresh map starts at its `maps.txt` Level, so `map-level 10` on a Level 85 map gives 95); it cannot set an exact level on a map that already has one. With a range (`mod 1 min` below `mod 1 max`), a value the game already rolled inside the range stands, so such a recipe can add less than a fixed one, never twice. Without a readable level on the map the game's own result stands. A map a recipe makes (for example `t22`, a fixed map, without `mod`) gets the line too, at its `maps.txt` Level; with `t22,mod` the input's level plus the add. Checked in game (Hell, test save, #422 build, single player): `usetype,nor,mod` took a Level 85 map to 95 and then 105 (the same map, hover `Area Level: 95`, `105`); `t22,mod` from a Level 90 map gave 100; a plain `t22` output showed `Area Level: 85`. An older result of 0 to 10 and no line was from before #422, when maps carried no level. A recipe that fails leaves the old map as it was, stamped with its unchanged value. Without the plugin hook (a part that did not match) the cube drops the `mod` on a map, and the `maps.txt` Level is used.

**Keep the stat rows where they are.** Once saved items carry `cartographer_map_level` or any of the seven `cartographer_mon_*` stats (`life`, `damage`, `speed`, `fire_res`, `cold_res`, `light_res`, `poison_res`) or `cartographer_map_density`, their rows in `itemstatcost.txt` must stay at the same position: restoring the `.bak`, or replacing the file with one that has more rows and running the installer again (it appends at a new id), makes saved items read the wrong stat or fail to load. The same goes for the stat's bit widths: items already saved with a stat are read with the widths it has now, so do not change them once items exist. The installer widens one row only, `cartographer_map_density` written with the early 11 / 10 / 512 widths (from a development build) to the 20-bit widths above; it touches no other row.

## Map item rarity and modifiers

A map item has the game's own quality. The installer sets the `Map` item type (`cmap`) to Rare on, Magic and Normal off, so the game rolls normal or rare quality for a map and gives a rare one affixes. Maps are meant to be normal, rare or unique, and a plugin hook makes a map the game rolls as magic normal, including the fallback after a failed set, rare or unique roll; a map forced magic by a cheat (`typ m`) or already existing stays magic, and the hook applies to any item with the map spell 16 (`Magic` 1 would mean always magic, so no column can do it; an existing `cmap` row is repaired to this; it is the one existing row the installer changes); the map's `misc.txt` row needs `compactsave` 0 (a compact item carries no quality or stats). A unique map is a `uniqueitems.txt` row.

| Quality | Where the modifiers come from |
|---|---|
| Normal | none |
| Rare | `magicprefix.txt` and `magicsuffix.txt` rows, and the `rareprefix.txt` and `raresuffix.txt` names, with `itype1` `cmap`; each `modNcode` is a `properties.txt` code, `Min` and `Max` its range |
| Unique | a `uniqueitems.txt` row with `code` = the map's `misc.txt` code, `prop1` to `prop12` as for any unique |

Added by `tools\install.ps1` (an existing row is never changed, except the `cmap` quality cells and the one old `cartographer_map_density` row below): eight `itemstatcost.txt` stats and a `properties.txt` property for each (seven monster stats and the bonus density). The monster stats are signed, -512 to 511, and shown as `+20% Monster Life` and so on. The density stat is wider, 20 bits, -524288 to 524287 per item (the most a saved item holds; vanilla item stats go to 22 bits), shown as `+25% Map Density`.

| Property | Stat | Monsters get |
|---|---|---|
| `mon-life` | `cartographer_mon_life` | `item_maxhp_percent` |
| `mon-damage` | `cartographer_mon_damage` | `damagepercent` |
| `mon-speed` | `cartographer_mon_speed` | `velocitypercent` |
| `mon-fire-res`, `mon-cold-res`, `mon-light-res`, `mon-poison-res` | `cartographer_mon_fire_res` and so on | `fireresist`, `coldresist`, `lightresist`, `poisonresist` |
| `map-density` | `cartographer_map_density` | not a monster stat: added to the map's `Density` (see below) |

Any other stat on the map item (a resistance, `str`, `item_magicbonus`) is the player's while in the map. When the map opens the plugin reads every stat on the item, takes the map level out, and applies the rest: the monster ones to every monster that spawns in the map, the player ones to the player (removed on leaving; `PlayerStats` `0` turns that off). The plugin log line `map stats for ...` lists what was read and applied.

Example rows (columns not named are as in the vanilla file; `spawnable` 1, `rare` 1, `itype1` `cmap`):

| File | Row |
|---|---|
| `magicprefix.txt` | `Name` `Brutish`, `mod1code` `mon-life`, `mod1min` 20, `mod1max` 40 |
| `magicsuffix.txt` | `Name` `of Resilience`, `mod1code` `res-all`, `mod1min` 5, `mod1max` 9 |
| `uniqueitems.txt` | `index` `Cartographer Test Unique`, `code` the map code, `prop1` `mon-life` 30, `prop2` `mon-fire-res` -20, `prop3` `res-all` 15, `prop4` `map-level` 95 (the map shows `Area Level: 95`, replacing the `maps.txt` Level) |

**Bonus density and magic find (#313).** An affix row's first mod is the property itself (the `mon-life` above). Its other mods are fixed values (`Min` = `Max`) for the map's density and for `item_magicbonus`, added up over all the item's affixes when the map opens. The density is the property `map-density` (a percent) and the magic find is the vanilla property `mag%` (`item_magicbonus`, a player stat while in the map). The `map-density` values on the item are summed and added to the map's `Density` from `maps.txt` when the map opens (a base of 0 works: 0 plus 75 is 75), with no cap in the plugin; a negative value only cancels positive ones (the result is never below 0, and 0 leaves the tileset's own density). A saved item holds one value of -524288 to 524287 for the stat, the sum of its affixes; a value outside it wraps when the item is saved (524288 reloads as -524288, which opens the map with no bonus). The plugin log line `map density` shows the sum. Example `magicprefix.txt` row: `mod1code` `mon-life` 20 to 40, `mod2code` `mag%` 15 to 15, `mod3code` `map-density` 25 to 25, so every `Brutish` map adds 15 magic find and 25 percent more monsters on top of the life roll.

Name text: the game shows an affix by its `Name` as a string key. Add the names to your strings (a missing one shows as the key, and the log notes `Missing string`).

## Stat catalogue (issue #539)

`tools\install.ps1` appends 64 more `itemstatcost.txt` stats and a `properties.txt` property for each, after the rows above (never moved, an existing row never changed). They are the generic catalogue: a mod's affix rows name the property and need no code. Each stat has a built-in route (`statplan builtInRoutes()`), listed under **Goes to**; a `statroutes.txt` row with the same `Stat` overrides it. All are signed. Most are 10 save bits, -512 to 511 (a percent or a small count, like the first seven). The **wide** ones (flat values that PD2 lets pass 511) are 14 save bits, -8192 to 8191, saved with an add of 8192: the attack rating, the elemental damage minimum and maximum, the flat absorbs, damage reduction, thorns, life regeneration, `map-uniques` and `map-drop-bonus`. As for the rows above, do not change a width once items carry the stat.

| Property | Stat | Goes to |
|---|---|---|
| `mon-tohit` | `cartographer_mon_tohit` | monsters: `tohit` |
| `mon-tohit-pct` | `cartographer_mon_tohit_pct` | monsters: `item_tohit_percent` |
| `mon-armor-pct` | `cartographer_mon_armor_pct` | monsters: `item_armor_percent` |
| `mon-dmg-fire-min` | `cartographer_mon_dmg_fire_min` | monsters: `firemindam` |
| `mon-dmg-fire-max` | `cartographer_mon_dmg_fire_max` | monsters: `firemaxdam` |
| `mon-dmg-ltng-min` | `cartographer_mon_dmg_ltng_min` | monsters: `lightmindam` |
| `mon-dmg-ltng-max` | `cartographer_mon_dmg_ltng_max` | monsters: `lightmaxdam` |
| `mon-dmg-cold-min` | `cartographer_mon_dmg_cold_min` | monsters: `coldmindam` |
| `mon-dmg-cold-max` | `cartographer_mon_dmg_cold_max` | monsters: `coldmaxdam` |
| `mon-dmg-cold-len` | `cartographer_mon_dmg_cold_len` | monsters: `coldlength` |
| `mon-dmg-mag-min` | `cartographer_mon_dmg_mag_min` | monsters: `magicmindam` |
| `mon-dmg-mag-max` | `cartographer_mon_dmg_mag_max` | monsters: `magicmaxdam` |
| `mon-dmg-pois-min` | `cartographer_mon_dmg_pois_min` | monsters: `poisonmindam` |
| `mon-dmg-pois-max` | `cartographer_mon_dmg_pois_max` | monsters: `poisonmaxdam` |
| `mon-dmg-pois-len` | `cartographer_mon_dmg_pois_len` | monsters: `poisonlength` |
| `mon-mastery-fire` | `cartographer_mon_mastery_fire` | monsters: `passive_fire_mastery` |
| `mon-mastery-ltng` | `cartographer_mon_mastery_ltng` | monsters: `passive_ltng_mastery` |
| `mon-mastery-cold` | `cartographer_mon_mastery_cold` | monsters: `passive_cold_mastery` |
| `mon-mastery-pois` | `cartographer_mon_mastery_pois` | monsters: `passive_pois_mastery` |
| `mon-mastery-mag` | `cartographer_mon_mastery_mag` | monsters: `passive_mag_mastery` |
| `mon-pierce-fire` | `cartographer_mon_pierce_fire` | monsters: `passive_fire_pierce` |
| `mon-pierce-ltng` | `cartographer_mon_pierce_ltng` | monsters: `passive_ltng_pierce` |
| `mon-pierce-cold` | `cartographer_mon_pierce_cold` | monsters: `passive_cold_pierce` |
| `mon-pierce-pois` | `cartographer_mon_pierce_pois` | monsters: `passive_pois_pierce` |
| `mon-absorb-fire` | `cartographer_mon_absorb_fire` | monsters: `item_absorbfire` |
| `mon-absorb-fire-pct` | `cartographer_mon_absorb_fire_pct` | monsters: `item_absorbfire_percent` |
| `mon-absorb-ltng` | `cartographer_mon_absorb_ltng` | monsters: `item_absorblight` |
| `mon-absorb-ltng-pct` | `cartographer_mon_absorb_ltng_pct` | monsters: `item_absorblight_percent` |
| `mon-absorb-cold` | `cartographer_mon_absorb_cold` | monsters: `item_absorbcold` |
| `mon-absorb-cold-pct` | `cartographer_mon_absorb_cold_pct` | monsters: `item_absorbcold_percent` |
| `mon-absorb-mag` | `cartographer_mon_absorb_mag` | monsters: `item_absorbmagic` |
| `mon-absorb-mag-pct` | `cartographer_mon_absorb_mag_pct` | monsters: `item_absorbmagic_percent` |
| `mon-dr` | `cartographer_mon_dr` | monsters: `normal_damage_reduction` |
| `mon-mdr` | `cartographer_mon_mdr` | monsters: `magic_damage_reduction` |
| `mon-dr-pct` | `cartographer_mon_dr_pct` | monsters: `damageresist` |
| `mon-mag-res` | `cartographer_mon_mag_res` | monsters: `magicresist` |
| `mon-deadly` | `cartographer_mon_deadly` | monsters: `item_deadlystrike` |
| `mon-crush` | `cartographer_mon_crush` | monsters: `item_crushingblow` |
| `mon-openwounds` | `cartographer_mon_openwounds` | monsters: `item_openwounds` |
| `mon-thorns` | `cartographer_mon_thorns` | monsters: `item_attackertakesdamage` |
| `mon-attackrate` | `cartographer_mon_attackrate` | monsters: `attackrate` |
| `mon-far` | `cartographer_mon_far` | monsters: `item_fasterattackrate` |
| `mon-fcr` | `cartographer_mon_fcr` | monsters: `item_fastercastrate` |
| `mon-fhr` | `cartographer_mon_fhr` | monsters: `item_fastergethitrate` |
| `mon-fbr` | `cartographer_mon_fbr` | monsters: `item_fasterblockrate` |
| `mon-regen` | `cartographer_mon_regen` | monsters: `hpregen` |
| `mon-cannotfreeze` | `cartographer_mon_cannotfreeze` | monsters: `item_cannotbefrozen` |
| `mon-halffreeze` | `cartographer_mon_halffreeze` | monsters: `item_halffreezeduration` |
| `mon-curse-res` | `cartographer_mon_curse_res` | monsters: `curse_resistance` |
| `mon-missile-pierce` | `cartographer_mon_missile_pierce` | monsters: `item_pierce` |
| `map-area-level` | `cartographer_map_area_level` | area param `AreaLevel` |
| `map-uniques` | `cartographer_map_uniques` | area param `Uniques` |
| `map-extra-groups` | `cartographer_map_extra_groups` | behaviour `extra_groups` |
| `map-extra-boss` | `cartographer_map_extra_boss` | behaviour `extra_boss` |
| `map-drop-tc` | `cartographer_map_drop_tc` | behaviour `drop_tc` |
| `map-drop-ethereal` | `cartographer_map_drop_ethereal` | behaviour `drop_ethereal` |
| `map-drop-socketed` | `cartographer_map_drop_socketed` | behaviour `drop_socketed` |
| `map-drop-bonus` | `cartographer_map_drop_bonus` | behaviour `drop_bonus` |
| `mon-lifesteal-pct` | `cartographer_mon_lifesteal_pct` | behaviour `lifesteal_pct` |
| `mon-phys-as-fire` | `cartographer_mon_phys_as_fire` | behaviour `phys_as_fire` |
| `mon-phys-as-cold` | `cartographer_mon_phys_as_cold` | behaviour `phys_as_cold` |
| `mon-phys-as-ltng` | `cartographer_mon_phys_as_ltng` | behaviour `phys_as_ltng` |
| `mon-phys-as-pois` | `cartographer_mon_phys_as_pois` | behaviour `phys_as_pois` |
| `mon-phys-as-mag` | `cartographer_mon_phys_as_mag` | behaviour `phys_as_mag` |

Monster stats go to every hostile monster of the map (the engine stats are read by the game as for a monster's own list: the table at the top of issue #536 lists which are known to work; `mon-crush`, `mon-openwounds`, `mon-thorns` and `mon-curse-res` are to be checked in game). The area params add to the map's own values when it opens: `map-area-level` adds to the area level (cut to 1 to 255, so the monsters' level and the panel follow), `map-uniques` adds percentage points to the map's `Uniques` (never below 0). The behaviours are summed per opened map: `map-drop-tc` is one chance in percent of one drop from a treasure class per kill, and the built-in route has no treasure class (a mod cannot be guessed): give it one with a `statroutes.txt` row (`Stat` `cartographer_map_drop_tc`, `Target` `Behaviour`, `Apply` `drop_tc`, `Param` the treasure class name), one row per class for classes of your own stats. A `drop_tc` with no `Param` does nothing. `map-drop-bonus`, `map-drop-ethereal`, `map-drop-socketed` and `map-extra-boss` are handled (see Map drop behaviours below). `map-extra-groups`, `mon-lifesteal-pct` and `mon-phys-as-*` are carried, shown on the item, and logged once as having no handler in this version (issue #540).

## statroutes.txt (optional)

Where a map item's stat goes. Every stat the item carries is routed: the `cartographer_mon_*` stats go to the monsters, `cartographer_map_density` adds to the map's `Density` (and `cartographer_map_area_level` and `cartographer_map_uniques` to its area level and `Uniques`), and any other stat goes to the player as before. A row here adds a route for a stat of your own mod, or overrides a built-in one. Edit it, run `cartographer check`.

| Column | Meaning |
|---|---|
| `Stat` | The itemstatcost.txt stat on the map item. Not `cartographer_map_level`. Each stat once. |
| `Target` | `Monster` (monsters get the `Apply` stat), `Player` (the player gets it), `Area` (adds to an area value), `Behaviour` (a number a behaviour reads), `None` (the stat does nothing). |
| `Apply` | Monster and Player: the itemstatcost.txt stat that is applied (blank on Player: the stat itself). Area: the value, `Density`, `AreaLevel` or `Uniques`. Behaviour: the behaviour key. Not another routed stat: routes do not chain. |
| `Value` | Optional whole number, not 0. Replaces the item's own value. Blank uses the item's value. |
| `Param` | Optional. Behaviour: a label told apart in the sum, e.g. which drop. Monster: the stat's layer as a whole number, for stats that need a skill or state number (a proc stat's layer is `(skill << 6) | level`). Ignored elsewhere. |

Values of the same area value or behaviour key add up over the item's affixes. A behaviour key no Cartographer version handles is noted by `cartographer check` and logged once, and the stat does nothing. `check` suggests the nearest name for a misspelt stat or target, and notes an `Apply` whose itemstatcost.txt `Op` is 13, which the game may not add the way the item shows.

Monster stats are applied to hostile monsters only: summons, mercenaries and other allies get none.

Retired: `mapstats.txt`, the `Properties` column and setting and `ItemStats`. A file or column left over is ignored and `cartographer check` says so.

## Map drop behaviours

Generic, mod-agnostic behaviours a map can have (issue #538). Cartographer applies them to every **hostile, non-minion monster** killed on the map's level; the stat router (issue #537) sums the values per opened map and sets them, and another plugin sets them through `SetMapBehaviours`. Mod-specific drop rules plug in through [cartographer.map-drop.v1](map-drop-service.md).

| Behaviour key | Param | Value | Effect |
|---|---|---|---|
| `drop_tc` | a treasure class name from TreasureClassEx | chance in percent | each kill rolls that class once with that chance; several keys are rolled independently |
| `drop_bonus` | | percent | extra picks of the monster's own treasure class: every full 100 is one sure extra pick, the rest is the chance of one more |
| `drop_ethereal` | | percent | chance a map drop is ethereal (the game still only makes an ethereal-capable item ethereal) |
| `drop_socketed` | | percent | chance a socketable map drop gets 1 or 2 sockets (the game cuts it to the item's own maximum; a two-handed weapon is not given more) |
| `extra_boss` | | count, 0 to 9 | that many more spawns of the map's `Boss`, in its room |

The built-in `cartographer_map_extra_groups` route has an empty Param, so its sum is dropped (a warning is logged once). `extra_groups` needs a `statroutes.txt` row whose Param is a monstats `Id`.

Minions never count. Not checked in game beyond the lane's Slot11 check: see [51](../reverse-engineering/cartographer/51-map-drop-behaviours.md).

### Combat behaviours (issue #540)

Read the same way (from the map's summed route keys). They apply to **hostile monsters** (alignment 0) of an opened map only.

| Behaviour key | Param | Value | Effect |
|---|---|---|---|
| `extra_groups` | a monstats `Id` | count, 0 to 13 | that many more monster groups of that monster in the map's region record (a monster already in `Monsters` gains weight; a new one is added while the record has room, 13 groups at most; weights are scaled to add up to 255 at most) |
| `lifesteal_pct` | | percent | every hit a hostile monster lands heals it by that percent of the damage dealt (physical plus element damage; the game caps it at the target's life) |
| `phys_as_fire`, `phys_as_ltng`, `phys_as_cold`, `phys_as_mag`, `phys_as_pois` | | percent | the monster's min and max physical damage, that percent of each, is added as damage of that element when it spawns (cold 50 frames, poison 100 frames) |

An `extra_groups` Id the map already lists adds weight to that monster, not a new group slot.

A game check without a map item: set `CARTOGRAPHER_TEST_ROUTING` (for example `extra_groups:quillrat1=3;lifesteal_pct=50;phys_as_fire=50`) before starting the game; the values are added to the map's sums, and the log says so. Unset, it does nothing. See [52](../reverse-engineering/cartographer/52-map-combat-behaviours.md).

### Fixed layout (d2r-tools#593)

| Behaviour key | Param | Value | Effect |
|---|---|---|---|
| `fixed_layout` | a `levels.txt` Id | non-zero selects it | the map opens that preset level instead of its slot; the game builds it from its DS1 |

A map item whose routed `fixed_layout` sum is non-zero opens that level. Everything the open does keys by that level: stats and routes, Density and AreaLevel, the Boss (in the room farthest from the entry), the map drop behaviours, the one-map gate, the panel and names, map sync and `open-extra.v1` sources. The maze and outdoor build hooks do not run on it. No selector, a value of 0 or no route row: the generated route, unchanged.

At load the level must be the mod's own (above 137) `DrlgType` 2 `levels.txt` row, not a slot or arena level, with a `lvlprest.txt` row (`LevelId`) whose every `File` cell exists under the mod's `data/global/tiles`. Otherwise `cartographer check` reports the route and the layout is not used: an item that selects it, or more than one layout, is refused before it is used up and kept.

## bosses.txt (optional)

The bosses a map's `Boss` can name. A boss is always an entry of its own here, never a vanilla one. See the README for the columns (`Name`, `Base`, `Mods`, `Minions`) and how `tools\install.ps1` writes a `superuniques.txt` row per entry, keyed `cartoboss:` plus the escaped Name.

- `Name` cannot be the name of a vanilla superunique or monster (any case) and cannot repeat; such a row is skipped and reported.
- `Base` must be a monstats `Id` that is not one of the base game's own bosses (`andariel` is refused; a mod's own boss-flagged monster is fine); `Mods` has up to 3 ids that exist in `monumod.txt`; `Minions` is 0 to 10. There is no entry limit, but an entry whose `superuniques.txt` row would be 512 or later is reported and skipped (the game's once-per-game spawn bitmap holds rows 0 to 511).
- `tools\install.ps1` runs the same checks, writes only the entries that pass, and rebuilds its `cartoboss:` rows each run (a renamed or removed entry loses its old row).
- A `Boss` in `maps.txt` that names a vanilla boss or monster, a `cartoboss:` key, or is not an entry here, is an error in the report; the map still loads and opens without a Boss.
- If the game has no `superuniques.txt` row for the entry (the installer was not run), the boss is spawned as a plain monster of its `Base` and the log says so. A boss with a row is always spawned as that superunique, in every room it falls back to and, if no room is left, at the player's own spot.

## mapevents.txt (optional)

What events exist. A map has `EventChance` percent chance of one event. One row is drawn by `Weight`. Without this file there are no events.

| Column | What to put | Default | Example |
|---|---|---|---|
| `Name` | Shown to the player when the event starts | none (required) | The Drowned King |
| `Kind` | `Boss`, `Ambush`, `Horde`, `Treasure` or `Shrine` | none (required) | Boss |
| `Spawn` | A monster `Id`, a unique monster name or an object name | none (required) | `Bishibosh` |
| `Count` | Minions (Boss), wave size (Ambush) or horde size (Horde). 1 to 200 | 1 | 6 |
| `Waves` | Number of waves (Ambush only; ignored on other kinds). 1 to 50 | 3 | 4 |
| `Drop` | A treasure class name. For Treasure, the drop. For Boss, extra loot | none | Act 5 (H) Super C |
| `Message` | Extra text shown when the event starts | none | The water churns... |
| `Weight` | How often it is drawn compared with the others. 0 switches the row off. Limit 1,000,000 | 1 | 2 |

Rules and limits:

- `Weight` 0 means the row is off: never drawn, no message. A negative `Weight` is an error: the row is skipped and `cartographer check` says why. A `Weight` above 1,000,000 is used as 1,000,000 and `check` warns. Only the proportions matter, so `5000` and `2000` work as written.
- `Count` must be 1 to 200 and `Waves` 1 to 50; a value outside that is an error and the row is skipped. `Waves` is only looked at on `Ambush` rows.
- A `Kind` that is not one of the five is an error, and `check` suggests the closest one ("Did you mean Boss?").
- A `Treasure` with no `Drop` still works but drops nothing special, so `check` warns.
- Errors name the line of the row in the file.

The kinds:

| Kind | What happens |
|---|---|
| `Boss` | A boss waits in the event room with `Count` minions |
| `Ambush` | When a player reaches the event room, `Waves` waves of `Count` of `Spawn` attack |
| `Horde` | The event room is packed with `Count` of `Spawn` |
| `Treasure` | A treasure monster is spawned and drops from `Drop` when killed (it does not flee). If `Spawn` is an object, a chest that drops from `Drop` is placed; it is always unlocked (its loot is not confirmed in game) |
| `Shrine` | An object (shrine, well or chest) is placed in the event room |

## cartographer.txt (optional)

Global settings, read when the game starts; `PlayerStats` is checked in game (single player). Two columns, `Setting` and `Value`; one setting per row. Setting names ignore case. A blank `Value` keeps the default. An unknown setting, or a value outside its range, is reported and the default is kept. Without the file, every default applies.

| Setting | Meaning | Default | Example |
|---|---|---|---|
| `EventChance` | Percent chance of an event per map, 0 to 100 | 20 | 30 |
| `PlayerStats` | `1` puts the `Players` rows of a map on the player while in the map (see above for what was checked); `0` turns it off; `0` or `1` | 1 | 0 |
| `MapNames` | `0` turns off a map's own name on its portal tooltip, the automap title and the game's own "Entering" text (experimental; seen in single player, multiplayer unverified); `0` or `1` | 1 | 1 |
| `MazeProbe` | `1` logs what the game builds for a maze, for debugging; `0` or `1` | 0 | 0 |
| `WovenProbe` | Debug only (issue #415): the `lvlprest.txt` `Def` of the first of 15 Cave copy rows; in a Lava map every straight-through room (exits W and E, or N and S) then uses the copy, and the room tile loader is hooked to log which tile-list slots each room fills. A non-zero value needs the 15 hand-added `lvlprest.txt` copy rows (note 33 section 10); without them Lava rooms get piece ids past the table and the game will likely crash. `0` is off; 0 to 65535 | 0 | 1092 |
| `Town` | The town the portal opens from. Only `Harrogath` works (maps are in Act 5, and a portal only reaches its own act) | Harrogath | Harrogath |
| `OutdoorProbe` | `1` logs what the game builds for an outdoor map, for debugging; `0` or `1` | 0 | 0 |
| `AutoCheck` | `1` runs a game check by itself in a Hell game, for test slots only; `0` or `1` | 0 | 0 |
| `AutoCheckMap` | The `Name` of the map `AutoCheck` opens, for test slots only | none | Shorelines |

## tilesets.txt (optional, advanced)

Adds your own room-piece set to a built-in tileset. Only for maze tilesets. Your rooms are used only by Cartographer maps. Not read by the plugin yet (see the table at the top).

| Column | What to put | Default | Example |
|---|---|---|---|
| `Name` | The name to use in `maps.txt` | none (required) | Mossy Cave |
| `Base` | The built-in tileset it copies | none (required) | Cave |
| `First` | The `Def` value of the "W" piece in the game's room piece table (`LvlPrest`); the other 14 follow it | none (required) | 1200 (illustrative) |

## arenas.txt (optional)

Declares fixed arena levels: a square, enclosed arena stamped from whole stock pieces of a frame-plus-fill tileset inside the border ring Blizzard made for them, the same in every game, with no exit but the portal or entry. It builds in a row of the mod's own `levels.txt` (no installer slot row), which must be Act 5 (`Act` 4), `DrlgType` 3 and the tileset's `LevelType` (27 for Mesa, 16 for Desert, 2 for Wilderness), and must not also be a `slots.txt` level. The level's `OffsetX`, `OffsetY`, `SizeX` and `SizeY` are read from that row; `SizeX` x `SizeY` must hold the interior plus the one-cell ring (8 tiles on each side). `OffsetX` / `OffsetY` plus the arena's tiles must stay under 6553: past that world position HD draws no floor (a signed 16-bit limit in subtiles), so the row is skipped. An arena is not a map: no portal item, no map event, Boss or stat, and it does not count as the game's one open map. A row that cannot be used is skipped with a line in `cartographer-report.txt` and the game builds that level itself. Other plugins read the arena through the content services in [ADR 0001](adr-0001-cartographer-standalone.md) (`cartographer.arena.v1`, see [arena-service.md](arena-service.md)).

| Column | What to put | Default | Example |
|---|---|---|---|
| `Name` | The arena's name, for the log and messages | none (required) | Uber Mephisto |
| `Level` | The mod's own `levels.txt` `Id` | none (required) | 150 |
| `Tileset` | A frame-plus-fill tileset with a row in the plugin: `Mesa`, `Desert`, `Wilderness` or `Kurast`. The arena's `levels.txt` row must have that tileset's `LevelType` (Mesa: 27, Desert: 16, Wilderness: 2, Kurast: 22). Any other name is refused and the message lists the accepted ones | Mesa | Mesa |
| `Width`, `Height` | The interior in 8-tile grid cells, without the ring: 1 to 14 wide, 1 to 12 high. 2 x 2 is 16 x 16 tiles of floor | 2, 2 | 4, 3 |
| `Fill` | A fill set of that tileset (Mesa: `Mesa1`, `Mesa2` or `Mesa3`; Desert: `Desert`; Wilderness: `Swamp` or `Tree`; Kurast: `Burbs`) | the tileset's last set (Mesa3, Desert, Tree, Burbs) | Mesa1 |
| `Entry` | The interior cell (`x,y`, counted from 0 at the top left) whose piece is the arrival | the bottom-centre cell | 1,1 |
| `Brightness` | Percent, 10 to 400 (HD only): lower is darker, higher is brighter, 100 is the tileset's look. The look applies while the player is in the arena's level, and it is the same as a map's `Brightness` (see [maps.txt](#mapstxt-required)). A value outside the range or not a whole number is reported and treated as blank | tileset's own | 150 |
| `Warmth` | Percent, 25 to 400 (HD only): the strength of the light around the player (above 100 is dimmer, below 100 stronger; not a colour), 100 is the tileset's look. The look applies while the player is in the arena's level, and it is the same as a map's `Warmth`. A value outside the range or not a whole number is reported and treated as blank | tileset's own | 60 |

The interior is packed largest piece first from the fill set (a Mesa 2 x 2 interior is one 16 x 16 piece; every Desert piece is 8 x 8) with no random draw; the engine picks each piece's DS1 variant from a level seed taken from the plan, so the layout is the same in every game and on every client. The arrival is the room of the piece that holds the `Entry` cell.

A Boss is not a column here: put it in `arenaspots.txt` as a `Monster` (a `bosses.txt` Name), so it spawns once per game at its named spot. Monsters, density, monster level and unique packs are not set here either: the arena builds in its own `levels.txt` row, so set `mon1..`, `MonDen`, `MonLvl` / `MonLvlEx` and `MonUMin` / `MonUMax` there. `Tileset` takes any frame-plus-fill tileset that has a row (Mesa and Desert so far).

## arenaspots.txt (optional)

Named spots in the fixed arenas of `arenas.txt`, one row per spot, the same in every game: a boss, an add, a chest, an altar, a portal or a marker, given once in data instead of as coordinates in a consumer. A spot with a `Monster` or an `Object` is spawned there once per game, when the room that holds it is populated; a spot with neither only names a place, for another plugin to read through `cartographer.arena.v1` ([arena-service.md](arena-service.md)). The file is read only when `arenas.txt` has an arena. A bad row is skipped with one line in `cartographer-report.txt`: an `Arena` that is not a `Name` in `arenas.txt` (or whose row was skipped), a repeated `Spot` in the arena (ignoring case), an `X` or `Y` outside the interior, no `OffsetX` / `OffsetY` for the arena's level in `levels.txt`, both `Monster` and `Object` set, a `Monster` that is not a `bosses.txt` entry, a `superuniques.txt` row or a `monstats.txt` Id, or an `Object` that is not an `objects.txt` `Class` or `Name` (or a row number). A name list the game's tables could not be read for is not checked.

| Column | What to put | Default | Example |
|---|---|---|---|
| `Arena` | A `Name` in `arenas.txt` | none (required) | Uber Mephisto |
| `Spot` | The spot's name, unique within the arena | none (required) | centre |
| `X`, `Y` | Tiles from the interior's top-left corner (the ring is not counted), counted from 0. A 2 x 2 arena has 0 to 15 | none (required) | 7, 7 |
| `Monster` | A `bosses.txt` entry, a `superuniques.txt` row or a `monstats.txt` Id, spawned at the spot | none | Lucion |
| `Object` | An `objects.txt` `Class` or `Name`, or a row number, created at the spot | none | Chest3 |

The spot is the centre of its tile. If the game refuses the exact spot (it is taken), the monster is spawned with the collision test skipped and the object at the nearest free spot of the same room (the free-spot search is asked for the spot itself first); an object given by name (`Class` or `Name`) needs the mod's own `objects.txt` in its excel folder, without it only a row number works; a spot is marked done before it spawns, so a spawn the game refused is not retried in that game; a spot is spawned only when Cartographer built the level from its plan (when the game builds the level itself the spot would land on its coordinates, so nothing spawns); the plugin log says where each unit went (`arena '<Name>' spot '<spot>'`). A superunique the game already spawned this game is spawned as its class instead (once per game, the game's rule).

## shapes.txt (optional, advanced)

Adds a new shape defined with numbers. A row based on `Open` keeps the open room grid: `Width`, `Height`, `BossRoom`, `MinPath`/`MaxPath` and `MinTurns`/`MaxTurns` (checked against the shortest path from the entrance to the boss room) still apply, as does the event position; `Straight` and the side room and loop columns do nothing, and a row that asks for side rooms (`MaxBranches`), extra loops (`MaxLoops`) or a `Loop` ring is refused. Use its name in the `Shape` column of `maps.txt` (ignoring case). Built-in shape names cannot be reused. Column names ignore case; an unknown or repeated column is an error. Cells are whole numbers, except `Loop` and `BossRoom`, which take `1` or `0` (or `yes` or `no`).

Every column except `Name` is optional. A blank column keeps the value of the base shape (`Base`) at the chosen `Size`. A row that can't be built is skipped with an error that names the line and column. The generator gives each layout a fixed amount of work (about 25 ms at most on a desktop), so a row that is too tight to build is reported as too tight right away instead of making the game wait. A row parses with at most 48 tries of that size, about a second at the very worst.

| Column | What to put | Default | Example |
|---|---|---|---|
| `Name` | The name to use in `maps.txt` | none (required) | Snake |
| `Base` | A built-in shape, or the `Name` of an earlier row, to start from | `Winding` | Branching |
| `MinPath`, `MaxPath` | Cells in the main path, entrance and boss room included. At least 4; a `Loop` needs an even number in range and at most 200 (and at most half of `Width` x `Height`) | the base shape's | 12, 16 |
| `Straight` | Percent chance to keep going straight at each step (0 to 100) | the base shape's | 30 |
| `MinTurns`, `MaxTurns` | Direction changes along the main path | the base shape's | 8, 99 |
| `MinBranches`, `MaxBranches` | Dead-end side rooms (at most half of `Width` x `Height`) | the base shape's | 2, 4 |
| `MinBranchLen`, `MaxBranchLen` | Cells in one side room (at least 1; `MaxBranchLen` at most half of `Width` x `Height`). `MinBranches` x `MinBranchLen`, plus 2 cells per `MinLoops`, must fit in the grid beside the main path | the base shape's | 1, 3 |
| `Loop` | `1` for a ring that returns to the entrance, `0` for a path | the base shape's | 1 |
| `MinLoops`, `MaxLoops` | Extra loops that rejoin the layout (at most half of `Width` x `Height`) | the base shape's | 0, 2 |
| `Width`, `Height` | Grid size in cells, 2 to 32 each. When blank, the caps above are checked against the grids of Medium, Large and ExtraLarge (6, 9 and 12) when the file loads, so a row has to fit the smallest. At `Small` (a 4 x 4 grid) it is checked when a `maps.txt` row uses the shape: a row that does not fit is refused with the reason | the `Size`'s grid | 9, 9 |
| `BossRoom` | `1` to place a boss room, `0` for none | the base shape's | 1 |
