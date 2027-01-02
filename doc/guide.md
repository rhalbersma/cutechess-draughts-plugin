# Matches between draughts engines

Cute Chess is a command line program: it has no board to look at. The examples are for Windows, where `^` at the end of a
line says that the command goes on at the next line. On Linux that is `\`.

## Start

1. Unpack Cute Chess in a folder of your own, not in "Program Files".
2. Unpack the extension in the folder `extensions` beside `cutechess-cli`, so that there is an `extensions\draughts\extension.json`.
3. Open the folder of `cutechess-cli` in Explorer, type `cmd` in the address bar and press Enter.

## Engines

Cute Chess installs engines from the websites of their authors, and adds them to its file `engines.json`:

```bat
cutechess-cli -install
cutechess-cli -install scan anadam
```

The first line shows which engines there are, for which games. To install all of them, give the file with the list in
place of the names: `cutechess-cli -install extensions/draughts/engines/catalog.json`. Each engine gets a folder of its
own in the folder `engines` beside `engines.json`. Cute Chess refuses a download that is not the one that the extension
was tested with.

For any other engine, write it in `engines.json` beside `cutechess-cli` yourself:

```json
[
  {
    "name": "Scan 3.1",
    "command": "C:\\engines\\scan_31\\scan.exe",
    "workingDirectory": "C:\\engines\\scan_31",
    "protocol": "hub",
    "arguments": ["hub"]
  }
]
```

| Protocol | The command |
|---|---|
| `hub` | the engine. Some need the argument `hub` |
| `cb` | the DLL of an engine for CheckerBoard, of 32 or 64 bits |
| `dxp` | `DAM.EXE` of Dam 2.2, or where a program waits for a DamExchange connection, such as `localhost:27531` or `COM2` |

## A match

100 games of international draughts, 10 seconds and 0.1 second a move, from 50 openings that are each played twice:

```bat
cutechess-cli ^
  -engine conf="Scan 3.1" -engine conf="AnaDam 2026-12-29" ^
  -each tc=10+0.1 -variant international ^
  -openings file=extensions/draughts/openings/international/3-move.epd format=epd order=random ^
  -games 2 -repeat -rounds 50 -pgnout games.pdn
```

[The README](../README.md#variants) has the other variants. `-concurrency 4` plays four games at a time, `-help` shows
all options, and Ctrl+C stops the match.

## Ratings

Cute Chess shows the Elo difference of two engines itself. For one list of ratings over many matches there is
[BayesElo](https://www.remi-coulom.fr/Bayesian-Elo/). With `bayeselo` in the same folder:

```bat
extensions\draughts\matchreport games.pdn | bayeselo
```

It takes more than one file, and results as 1-0 or as 2-0, so matches that were not played in Cute Chess can be added. After
the ratings comes how likely each engine is to be better than each other, in tenths of a percent. With only a few games
neither means much.

## Engines for CheckerBoard

Each engine starts with its own settings, not with those that you chose in CheckerBoard, and it leaves those alone. So say
what you want, after `-each` for all engines or after `-engine` for one:

| Option | Meaning |
|---|---|
| `option.hashsize=128` | the memory for its hash table, in MB. Without it the engines use very different sizes |
| `option.dbpath=C:\databases` | the folder with endgame databases |
| `option.dbmbytes=1024` | the memory for endgame databases, in MB |
| `option.increments=false` | for old engines that stop when the time has an increment, such as Kingscourt Cake |

Not every engine has every option. `-debug` shows what an engine has. GuiNN and Dark Horse need a file of KingsRow,
`egdb64.dll`, beside their own. `-install` puts it there, and installs KingsRow for it.

An engine for CheckerBoard cannot say that it plays giveaway or breakthrough. So every engine for checkers accepts
`checkers-giveaway` and `checkers-breakthrough` too, and only one that was made for those plays them well. Some engines even say
checkers when they play something else. For those, name the game: with `"arguments": ["brazilian"]` in `engines.json`, or with
`arg=brazilian` after `-engine`.

## Dragon

`-install` cannot get [Dragon](https://mdgsoftware.nl/draughts/install.html), because its website only gives it to a browser.
It plays international draughts:

1. Download the installer with your browser, and run it.
2. Copy the folder `C:\ProgramData\MDG Software\Dragon Dammen\endgame\drd2` into the folder `endgame` of Dragon itself, where its
   engine looks for it.
3. Add the engine to the list in `engines.json`, with the folder where you installed it:

```json
{
  "name": "Dragon",
  "command": "C:\\dragon\\dragon64r.exe",
  "workingDirectory": "C:\\dragon",
  "protocol": "hub",
  "arguments": ["hub", "-enginedir", "."]
}
```

## Dam 2.2

Dam is a program with a window, made for people. The extension starts it out of sight and answers what it asks. It needs whole
minutes for a game, and no increment, such as `tc=5:00`. It divides those over 100 moves, which `option.moves` changes, and
always thinks a second or so. Your own settings of Dam stay as they are.

## Other programs with DamExchange

Start such a program yourself and have it wait for a connection, which is often somewhere in its menu. If it asks whether
you accept a game, accept it, and have the computer play.
