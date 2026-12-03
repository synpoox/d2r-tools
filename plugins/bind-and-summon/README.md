# Bind And Summon

A D2RLoader plugin for Diablo II: Resurrected that keeps your summons and bound demons when you leave a game and brings
them back when you enter the next one. It can also let Raise Skeleton and Raise Skeletal Mage work without a corpse.
MIT licensed.

An independent rewrite of the behaviour of yinyin333333's Bind And Summon plugin (D2RLoader hub). No code of the
original is used; its settings file keeps working. See [NOTICE.md](NOTICE.md).

## Features

- **Summons come with you**: skeletons, golems, Valkyries, wolves, spirits, shadows and the Warlock's demons are kept
  when you Save and Exit and summoned next to you in the next game, at your current skill level.
- **More than one bound demon**: D2R itself keeps one bound demon; the rest come back too.
- **Any class**: bound demons are kept for other classes too (Bind Demon from an item).
- **Skeletons without a corpse** (optional).

Iron Golem is left to D2R (it already keeps it), Revive is not kept (it expires), and pets that do not follow you
(traps, Hydras, Blade Sentinels, Dopplezons) are not kept. Kept pets live in memory: closing the game forgets them.

## Requirements

- Diablo II: Resurrected 3.3 or later (Battle.net or Steam). Other versions are attempted.
- D2RLoader (tested on 1.4.0)

Works in games you host (single player, or a TCP/IP game you created).

## Installation

1. Close the game.
2. Copy `bind-and-summon.dll` to `<game>\d2rloader\plugins\`.
3. Start the game through D2RLoader.

The first start writes the settings file `<game>\d2rloader\config\bind-and-summon.toml`.

## Configuration

Edit `<game>\d2rloader\config\bind-and-summon.toml`, then restart the game. Each class option follows the summon
skill's Skills.txt charclass, whoever casts it.

```toml
[bindandsummon]
bind-demon-multiple = true              # keep more than one bound demon
bind-demon-all-classes = true           # keep bound demons for every class, not only the Warlock
necromancer-summon-persistence = true   # also amazon-, sorceress-, paladin-, barbarian-, druid-, assassin-, warlock-
nonclass-summon-persistence = true      # summon skills with no charclass
corpse-free-skeleton-summon = true      # false keeps the corpse requirement
```

`bind-and-summon` in the console prints what was kept and brought back.

## License

[MIT](LICENSE) © Synpoo.

Diablo® II: Resurrected is a trademark of Blizzard Entertainment, Inc. This project is not affiliated with or
endorsed by Blizzard Entertainment.
