# Matches between draughts engines

Cute Chess is a command line program: it has no board to look at. [The manual](https://rhalbersma.github.io/cutechess-draughts-extension/) has each command for
the Command Prompt, for PowerShell and for bash, with a button to copy it. On GitHub you only see them for the Command Prompt, where
`^` at the end of a line says that the command goes on at the next line.

## Start

1. Unpack Cute Chess in a folder of your own, not in "Program Files".
2. Unpack the extension in the folder `extensions` beside `cutechess-cli`, so that there is an `extensions\draughts\extension.json`.
3. Open the folder of `cutechess-cli` in Explorer, type `cmd` in the address bar and press Enter. For PowerShell, type
   `powershell`.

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
| `dxp` | `DAM.EXE` of Dam 2.2, or [another program with DamExchange](#other-programs-with-damexchange), such as `localhost:27531` or `COM2` |

## A match

100 games of international draughts, 10 seconds and 0.1 second a move, from 50 openings that are each played twice:

```bat
cutechess-cli ^
  -variant international ^
  -engine conf="Scan 3.1" ^
  -engine conf="AnaDam 2026-12-29" ^
  -each tc=10+0.1 ^
  -openings file=extensions/draughts/openings/international/3-move.epd format=epd order=random ^
  -games 100 -repeat ^
  -pgnout games.pdn
```

[The introduction](index.md#variants) has the other variants. `-concurrency 4` plays four games at a time, `-help` shows
all options, and Ctrl+C stops the match.

## Ratings

Cute Chess shows the Elo difference of two engines itself. For one list of ratings over many matches there is
[BayesElo](https://www.remi-coulom.fr/Bayesian-Elo/). With `bayeselo` in the same folder:

```bat
extensions\draughts\matchreport games.pdn | bayeselo
```

It takes more than one file, and results as 1-0 or as 2-0, so matches that were not played in Cute Chess can be added. That
goes for checkers from CheckerBoard too, where 1-0 is a win for black. First come the wins, losses and draws of each engine,
and for two engines the Elo difference and the likelihood of superiority (LOS) with a decimal, as Cute Chess has them.
Between those is normalized Elo (nElo), which compares the difference with the spread of the results. So it still shows an
improvement where nearly all games are draws and Elo hardly moves. Then come the ratings of BayesElo, whose `+` and `-` are
margins and not wins and losses, and how likely it thinks each engine is to be better than each other, in percent. With only a
few games neither means much. [The migration guide](migration.md#a-match) has examples for a match, a gauntlet and a round robin.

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

With DamExchange one program asks for the games, the initiator, and the other one accepts them, the follower. Cute Chess can be
either, so the other program can be the other one.

**The other program follows.** Start it yourself and have it wait for a connection, which is often somewhere in its menu. If it
asks whether you accept a game, accept it, and have the computer play. Cute Chess then has all to say about the match:

```bat
cutechess-cli ^
  -variant international ^
  -engine name=KingsRow proto=dxp cmd=localhost:27531 ^
  -engine conf="Scan 3.1" ^
  -each tc=5:00 ^
  -games 2 ^
  -pgnout games.pdn
```

**The other program initiates.** Say so with `arg=initiator`, start Cute Chess first, and then have the other program make a
connection and start its match:

```bat
cutechess-cli ^
  -variant international ^
  -engine name=KingsRow proto=dxp cmd=localhost:27531 arg=initiator tscale=10 ^
  -engine conf="Scan 3.1" ^
  -each tc=5:00 ^
  -games 2 ^
  -pgnout games.pdn
```

Now both programs have a match of their own, and the two must be the same. Set the other program to the same time and the same
number of games, and mind that

- the program that has white in the first game comes first in the command. KingsRow takes white;
- both start from the same positions in the same order, for which Cute Chess reads the same PDN file with
  `-openings file=2move_ballots.pdn format=pgn` and `-repeat`, or from the normal start position without `-openings`;
- `tscale=10` gives you some minutes, in place of half a minute, to start the other match.

If the other program asks for another game than the one that Cute Chess starts, it gets no game, and Cute Chess ends its own one
with the reason, such as `the other program asks for a game with white`. With `-debug` you see it.

In both ways the other program can end a game itself, as KingsRow does with a position that it has in its databases. Cute Chess takes
its word for it: the game is drawn, or won for the one that it says. A program that ends a game without saying why loses it.
