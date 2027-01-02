# Migration

What you did in another program, and how you do it with Cute Chess and this extension. Your engines, their databases and your files
with start positions stay where they are. [The installation](installation.md) comes first, and [the examples](examples.md) have
the commands for each kind of match. On GitHub the commands are those for the Command Prompt, and
[the manual](https://rhalbersma.github.io/cutechess-draughts-extension/migration/) has them for PowerShell and bash too.

| | CheckerBoard | Hub | Tmgr | Cute Chess |
|---|---|---|---|---|
| Engines for | CheckerBoard | Hub | Hub | both, and DamExchange |
| Games | each 8x8 game that an engine plays | international, Frisian | international | [36 on 8x8 and 10x10](index.md#variants) |
| Engines in a match | 2 | 1, against itself or you | 2 | 2 or more |
| Games at the same time | 1 | 1 | as many as you want | as many as you want |
| Settings are in | its menus | `hub.ini`, `engine.ini` | `tmgr.ini` | the command, `engines.json` |
| Board on the screen | yes | yes | no | no |
| Goes on with a match that was stopped | yes | no | yes | no |
| Uses an endgame database to end a game | no | no | yes | no |
| Elo difference, SPRT | no | no | no | yes |

So keep the other program for what Cute Chess does not do: looking at a board, playing against an engine yourself and analyzing
a game.

- [From CheckerBoard](#from-checkerboard)
- [From DamExchange](#from-damexchange)
- [From Hub](#from-hub)
- [From Tmgr](#from-tmgr)
- [The other way: DamExchange in Hub and Tmgr](#the-other-way-damexchange-in-hub-and-tmgr)

## From CheckerBoard

### The engines

Each is a DLL in the folder `engines` of CheckerBoard. Add it to the `engines.json` of Cute Chess from there, with 32 or
64 bits:

```json
[
  {
    "name": "Cake",
    "command": "C:\\CheckerBoard\\engines\\cake_189k.dll",
    "workingDirectory": "C:\\CheckerBoard\\engines",
    "protocol": "cb"
  }
]
```

Or leave it to `cutechess-cli -install cake`, which has all engines that come with CheckerBoard but Saltare.

### The window "Start Engine Match"

It is in the menu "Developer", "Engine Match". A match uses settings from some other menus too.

| Start Engine Match | Cute Chess |
|---|---|
| Match repeat count: 2 | `-rounds 2` |
| Allow early game adjudication | nothing. A game goes on until the rules end it, or `-maxmoves` |
| Start positions: 3-move | `-openings file=extensions/draughts/openings/checkers/3-move-cb.epd format=epd` |
| Start positions: from a PDN file | `-openings file=my_ballots.pdn format=pgn`. The other way around, CheckerBoard can use `4-move.pdn`, `5-move.pdn` and `11-man.pdn` of `openings/checkers` |
| each start position with both colors, which has no button | `-games all -repeat` |
| Handicap mode, Engine 2's time multiplier: 2 | a time for each: `-engine conf="Cake" tc=10+0.1 -engine conf="Easy Checkers" tc=20+0.2` |
| Start | Enter |
| Resume, after game 40 | `-openings` with `start=21` after the file, as 20 start positions are done, and `-games 248` |
| Escape, during the match | Ctrl+C |

### The menu "Options"

| Options | Cute Chess |
|---|---|
| Level, 5 seconds | `-each st=5`. In CheckerBoard it is an average, and here the most for each move. `tc=5+5` has the same 5 seconds to save from |
| Level, 1 minute | `-each st=60` |
| Level, Incremental, Initial time 60, Increment 0.5 | `-each tc=60+0.5` |
| Level, Instant or Infinite | not for a match |
| Level, Exact | nothing, as in a match of CheckerBoard |
| 3-move deck, Normal openings | `3-move-cb.epd` |
| 3-move deck, Normal and Mail-play openings | `3-move.epd` |
| 3-move deck, Probably lost openings | `3-move-barred.epd` |
| Directories, Match Game Directory | the folder of the file after `-pgnout` |
| Low priority mode | start the command with `start /low /b /wait` |
| Mode, Display, Piece Set, Colors, Sound, User book | nothing: there is no board |

### The menu "Engine"

An option of an engine goes after that `-engine`, or after `-each` if it is for both:

| Engine | Cute Chess |
|---|---|
| Select, primary and secondary engine | `-engine conf="Cake" -engine conf="KingsRow"`. The first one has white in the first game, and the primary one black |
| the game that the engine plays | `-variant checkers`, which is always needed |
| Options, Opening Book: best moves, good moves, all kinds of moves, no book | `option.book=3`, `2`, `1`, `0` |
| Options, Hashtable: 128 MB | `option.hashsize=128` |
| Options, Endgame DB: 1024 MB | `option.dbmbytes=1024` |
| Options, Solve Mode | `option.solve=1` |
| Options, All Scores | nothing: it is for analysis |
| More Options, WLD Database: Enable, Limit max pieces, Directory | `option.enable_wld=1 option.max_dbpieces=8 option.dbpath=C:\databases` |
| More Options, Auxiliary Database: Enable, Directory | `option.enable_mtc=1 option.mtcpath=C:\mtc` |
| More Options, Opening Book File | `option.bookfile=kr_english.odb` |
| More Options, Search threads | `option.searchthreads=4` |
| Command | nothing |

An engine has only some of these options, in both programs.

### The files

CheckerBoard writes these in `Documents\Martin Fierz\CheckerBoard\games\matches`:

| File | Cute Chess |
|---|---|
| `match.pdn` | `-pgnout match.pdn` |
| `stats.txt`, the score | on the screen after each game, with the Elo difference |
| `match_progress.txt`, a `+`, `-` or `=` for each game | on the screen, a line for each game |
| `matchlog.txt`, what the engines say | `-debug all > matchlog.txt` |

The old `match.pdn` files still count. `matchreport` takes them together with new ones, for one list of ratings. In checkers 1-0 in
CheckerBoard is a win for black, and `matchreport` knows that. It takes a match from a PDN file of start positions for one of
checkers, as CheckerBoard doesn't write which game it was.

### The matches

[The examples](examples.md) have the commands, with matches that were played in CheckerBoard:
[all ballots once](examples.md#a-match), [more rounds](examples.md#more-rounds), and as one command
[a gauntlet](examples.md#a-gauntlet) and [a round robin](examples.md#a-round-robin), which are several matches in CheckerBoard.

### What is different from CheckerBoard

- An engine does not get the settings that it has in CheckerBoard. Give those that matter in the command. CheckerBoard keeps
  its own.
- CheckerBoard ends a game when an engine calls it a draw, and with early game adjudication also when it calls it won or lost. Cute
  Chess does not ask the engine, so games are longer and a mistake in a won ending counts.
- CheckerBoard stops a game after 300 moves of both sides together, or 200 with early game adjudication, and its result is unknown.
  `-maxmoves 150` stops it there too, but as a draw.
- CheckerBoard lets an engine go on when its time is over. Here it loses the game. `timemargin=100` lets it go 100 milliseconds over.
- With `-concurrency 4` four games at a time use four times the memory.

## From DamExchange

Two programs with windows, such as KingsRow and Dragon, play each other without anything between them, where one asks for the games
and the other accepts them. With Cute Chess between the two you get the score, one PDN file and a check of each move, and the
opponent can be any engine, with or without a window.

| KingsRow | Cute Chess |
|---|---|
| "Wait for DXP connection" | `-engine name=KingsRow proto=dxp cmd=localhost:27531` |
| "Make DXP connection", "Start match" | `-engine name=KingsRow proto=dxp cmd=localhost:27531 arg=initiator` |

[The installation](installation.md#other-programs-with-damexchange) has the whole command for both, and what must be the same in the two programs.

## From Hub

### The engine in `hub.ini`

The first two lines of `hub.ini` become an engine in `engines.json`. The words after the program are its
`arguments`:

```ini
engine-dir = C:\engines\scan_31
engine-command = scan.exe hub
```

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

### The settings

| Hub | Cute Chess |
|---|---|
| `game-variant = frisian` | `-variant frisian` |
| `game-time = 3` and `game-moves = 75` | `tc=75/3:00` |
| `game-time = 1` and `game-inc = 0.5` | `tc=1:00+0.5` |
| any line of `engine.ini`, such as `tt-size = 24` | `option.tt-size=24` |
| `variant = bt` in `engine.ini` | `-variant international-breakthrough`, and the engine is told so |
| key 2, the engine against itself | the same engine twice, with two names: `-engine conf="Scan 3.1" name=A -engine conf="Scan 3.1" name=B` |
| key S, `game.pdn` | `-pgnout games.pdn` saves every game |
| `log = true` | `-debug` |

An engine that works in Hub needs no change. Cute Chess itself speaks UCI, and `hub_to_uci_bridge` stands between the two.

## From Tmgr

### The engines in `tmgr.ini`

The two parts `[Engine]` of `tmgr.ini` become engines in `engines.json`, as for [Hub](#from-hub). Every `set-param` can
be there too, under `options`, or in the command as `option.NAME=VALUE`:

```json
[
  {
    "name": "KingsRow",
    "command": "C:\\projects\\kr-hub\\kr_hub.exe",
    "workingDirectory": "C:\\projects\\kr-hub",
    "protocol": "hub",
    "options": [
      { "name": "egdb-wld-path", "value": "d:\\db_intl\\wld_v2" },
      { "name": "tt-mem", "value": 256 }
    ]
  }
]
```

### The match in `tmgr.ini`

| `tmgr.ini` | Cute Chess |
|---|---|
| `start-pos-file = 2move_ballots.pdn` | `-openings file=extensions/draughts/openings/international/2move_ballots.pdn format=pgn`, where the two files of Tmgr are. There is a `3-move.pdn` too, which Tmgr can use: 493 openings lead to 330 positions, and it has each only once |
| `games = 158`, `parallel-matches = 4` | `-games all -repeat -rounds 4 -concurrency 4`: one match of 632 games, four at a time |
| `time = 60`, `inc = 0.5` | `-each tc=60+0.5` |
| `time = 30`, `moves = 75` | `-each tc=75/30 -maxmoves 75` |
| `draw-count = 5`, `draw-score = 0.07` | `-draw movenumber=40 movecount=5 score=7` |
| `win-score = 20` | `-resign movecount=3 score=2000` |
| `draw-pieces`, `egdb-wld-path` in `[General]` | nothing |
| `match1.pdn`, `match2.pdn` and so on | `-pgnout match.pdn`, one file for all games |
| `tmstats.txt` | the score after each game, and the Elo difference, on the screen |
| `-l` | `-debug all` |
| `-t` | always: each move in the PDN file has its score, depth and time |
| `-r` | nothing. Start a match for the rest of the games, with the same file after `-pgnout`, which grows |

### The same match as one command

This is the `tmgr.ini` that comes with Tmgr, without the settings of the engines:

```bat
cutechess-cli ^
  -variant international ^
  -engine conf="KingsRow" ^
  -engine conf="Scan 3.1" ^
  -each tc=75/30 ^
  -openings file=extensions/draughts/openings/international/2move_ballots.pdn format=pgn ^
  -games all -repeat -rounds 13 ^
  -maxmoves 75 -draw movenumber=40 movecount=5 score=7 ^
  -pgnout match.pdn
```

```bat
extensions\draughts\matchreport match.pdn | bayeselo
```

A round is all 79 openings with both colors, 158 games. The 2,000 games of that `tmgr.ini` are almost 13 rounds, and 13 whole ones
are 2,054 games.

This is the report of one round, as a trial: 3 seconds in place of 30, and neither engine with its databases.

```text
Name           W      L      D
Scan 3.1      15     12    131
KingsRow      12     15    131
Elo difference: 6.6 +/- 22.4, nElo: 16.0 +/- 54.2, LOS: 71.8 %

Rank Name       Elo    +    - games score oppo. draws
   1 Scan 3.1     3   11   11   158   51%    -3   83%
   2 KingsRow    -3   11   11   158   49%     3   83%
          Sc Ki
Scan 3.1     71
KingsRow  28
```

That is far too short a match to say which one is better.

### What is different from Tmgr

- Scores are in hundredths of a man, so 0.07 in Tmgr is 7 here. `-draw` and `-resign` are for the whole match, and not for each
  engine. A draw needs a low score from both.
- An engine whose clock runs out loses the game. Tmgr looks at the position, and may give a draw or a win. `timemargin=100` lets
  an engine go 100 milliseconds over.
- `-maxmoves` makes every game that is too long a draw, whatever the scores and the databases say.
- The rules for a draw are those of the FMJD, all of them. Besides three times the same position and 25 moves with kings only,
  there are the 16 and the 5 moves for endings with a few kings.
- A program with DamExchange can end a game itself, with a claim instead of a move. Cute Chess takes that result. Tmgr has no
  answer to it, and stops the match without counting the game.

## The other way: DamExchange in Hub and Tmgr

Hub and Tmgr can also play against a program with DamExchange, such as Dragon, without Cute Chess. For that this extension has
`dxp_to_hub_bridge.exe`, which makes an engine for Hub of such a program. It needs no other file. Have the program wait for a
connection, and start Hub or Tmgr after that.

### By hand, in Hub

These lines in `hub.ini`, with the address of the program:

```ini
engine-dir = C:\cutechess\extensions\draughts\protocols
engine-command = dxp_to_hub_bridge.exe localhost 27531
```

Press G to have the program play the side that is to move, and make the moves of the other side on the board yourself.

### A match, in Tmgr

One of the two engines in `tmgr.ini`:

```ini
[Engine]
engine-dir = C:\cutechess\extensions\draughts\protocols
engine-command = "dxp_to_hub_bridge.exe localhost 27531"
```

- Use `parallel-matches = 1`, as the program plays one game at a time.
- DamExchange has the time in whole minutes.
- For KingsRow use its version for Hub, as it claims the end of a game over DamExchange.
