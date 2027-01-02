# Coming from CheckerBoard, Hub, Tmgr or DamExchange

What you did in another program, and how you do it with Cute Chess and this extension. Your engines, their databases and your files
with start positions stay where they are. [The guide](guide.md) says how to install and how to play a first match.

| | CheckerBoard | Hub | Tmgr | Cute Chess |
|---|---|---|---|---|
| Engines for | CheckerBoard | Hub | Hub | both, and DamExchange |
| Games | each 8x8 game that an engine plays | international, Frisian | international | [36 on 8x8 and 10x10](../README.md#variants) |
| Engines in a match | 2 | 1, against itself or you | 2 | 2 or more |
| Games at the same time | 1 | 1 | as many as you want | as many as you want |
| Settings are in | its menus | `hub.ini`, `engine.ini` | `tmgr.ini` | the command, `engines.json` |
| Board on the screen | yes | yes | no | no |
| Goes on with a match that was stopped | yes | no | yes | no |
| Uses an endgame database to end a game | no | no | yes | no |
| Elo difference, SPRT | no | no | no | yes |

So keep the other program for what Cute Chess does not do: looking at a board, playing against an engine yourself and analyzing
a game.

## From CheckerBoard

**Engines.** Each is a DLL in the folder `engines` of CheckerBoard. Add it to the `engines.json` of Cute Chess from there, with 32 or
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

**A match.** In CheckerBoard it is in the menu "Developer", "Engine Match", and uses settings from some other menus too. This is the
window "Start Engine Match":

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

The menu "Options":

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

The menu "Engine". An option of an engine goes after that `-engine`, or after `-each` if it is for both:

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

And what CheckerBoard writes, in `Documents\Martin Fierz\CheckerBoard\games\matches`:

| File | Cute Chess |
|---|---|
| `match.pdn` | `-pgnout match.pdn` |
| `stats.txt`, the score | on the screen after each game, with the Elo difference |
| `match_progress.txt`, a `+`, `-` or `=` for each game | on the screen, a line for each game |
| `matchlog.txt`, what the engines say | `-debug all > matchlog.txt` |

The 144 ballots that CheckerBoard selects by default, 288 games:

```bat
cutechess-cli ^
  -engine conf="Cake" -engine conf="KingsRow" ^
  -each tc=10+0.1 option.hashsize=128 -variant checkers ^
  -openings file=extensions/draughts/openings/checkers/3-move-cb.epd format=epd ^
  -games all -repeat -pgnout match.pdn
```

**Known matches.** In 2004 the authors of KingsRow and Cake had their engines play
[all 156 ballots of 3 moves four times](http://edgilbert.org/EnglishCheckers/MatchAnnounce.htm), at 1 minute a move and with their
own opening books. That is 2 rounds of all ballots with both colors. CheckerBoard ran it on two computers. With the engines of today:

```bat
cutechess-cli ^
  -engine conf="Cake 1.89k" -engine conf="KingsRow 1.21" ^
  -each st=60 option.book=3 -variant checkers ^
  -openings file=extensions/draughts/openings/checkers/3-move.epd format=epd ^
  -games all -repeat -rounds 2 -pgnout match.pdn
```

One game after the other, that match took over 5 days. `matchreport` reads
[the 624 games](http://edgilbert.org/EnglishCheckers/downloads/kr-cake-match.zip) that CheckerBoard wrote then. This is what
`matchreport kr114o-cakeM105-60s.pdn cakeM105-kr114o-60s.pdn | bayeselo` makes of them:

```text
Name                               W      L      D
Cake Manchester 1.05               3      1    620
KingsRow 1.14o by Ed Gilbert       1      3    620
Elo difference: 1.1 +/- 2.2, nElo: 13.9 +/- 27.3, LOS: 84.1 %

Rank Name                           Elo    +    - games score oppo. draws
   1 Cake Manchester 1.05             0    1    1   624   50%     0   99%
   2 KingsRow 1.14o by Ed Gilbert     0    1    1   624   50%     0   99%
                              Ca Ki
Cake Manchester 1.05             86
KingsRow 1.14o by Ed Gilbert  13
```

The margins are larger than the differences, so those 624 games don't tell which one was better.

Have both engines play both colors in such a match. By default BayesElo gives White 33 Elo more, and expects as few draws, as in
chess. The commands of `matchreport` have it estimate both from the games, and it can only tell the color from the engine if each
engine had both.

In 2026 the author of Dark Horse had version 1.2 play
[KingsRow 1.21 from all 2,253 drawn ballots with 11 men](https://damforum.nl/viewtopic.php?p=153765#p153765), with both colors. That
was at 0.1 seconds a move, with one thread, 128 MB for the hash table, 512 MB for a database of 8 pieces, and no opening book:

```bat
cutechess-cli ^
  -engine conf="Dark Horse 1.2" -engine conf="KingsRow 1.21" ^
  -each st=0.1 timemargin=100 option.book=0 option.searchthreads=1 option.hashsize=128 ^
  option.enable_wld=1 option.max_dbpieces=8 option.dbmbytes=512 option.dbpath=C:\databases ^
  -variant checkers ^
  -openings file=extensions/draughts/openings/checkers/11-man.epd format=epd ^
  -games all -repeat -pgnout match.pdn
```

Only the totals of that match are known, and for those `matchreport match.pdn | bayeselo` shows:

```text
Name                W      L      D
DarkHorse 1.2     201     17   4288
KingsRow 1.21      17    201   4288
Elo difference: 14.2 +/- 2.2, nElo: 65.6 +/- 10.1, LOS: 100.0 %

Rank Name            Elo    +    - games score oppo. draws
   1 DarkHorse 1.2     6    1    1  4506   52%    -6   95%
   2 KingsRow 1.21    -6    1    1  4506   48%     6   95%
               Da Ki
DarkHorse 1.2    100
KingsRow 1.21   0
```

Here the difference is well outside its margin. Harder ballots, a short time and no opening books leave fewer draws, and so a match
tells more.

At 0.01 seconds a move Dark Horse 1.2 played three engines from the same ballots: KingsRow 1.21, Cake 1.89f and its own version 1.1.1.
In CheckerBoard those are three matches, and here it is one tournament, a gauntlet. Without `-tournament gauntlet` every engine plays
every other one. Two engines play all their 4,506 games before the next two start:

```bat
cutechess-cli -tournament gauntlet ^
  -engine conf="Dark Horse 1.2" -engine conf="Dark Horse 1.1.1" -engine conf="KingsRow 1.21" -engine conf="Cake 1.89f" ^
  -each st=0.01 timemargin=100 option.book=0 option.searchthreads=1 option.hashsize=16 ^
  option.enable_wld=1 option.max_dbpieces=8 option.dbmbytes=2048 option.dbpath=C:\databases ^
  -variant checkers ^
  -openings file=extensions/draughts/openings/checkers/11-man.epd format=epd ^
  -games all -repeat -pgnout match.pdn
```

From the totals of those three matches BayesElo makes one list of ratings:

```text
Name                  W      L      D
DarkHorse 1.2      1461    129  11928
DarkHorse 1.1.1      81    113   4312
KingsRow 1.21        31    545   3930
Cake 1.89f           17    803   3686

Rank Name              Elo    +    - games score oppo. draws
   1 DarkHorse 1.2      16    1    1 13518   55%    -5   88%
   2 DarkHorse 1.1.1    14    2    2  4506   50%    16   96%
   3 KingsRow 1.21     -11    1    1  4506   44%    16   87%
   4 Cake 1.89f        -19    1    1  4506   41%    16   82%
                 Da Da Ki Ca
DarkHorse 1.2       98100100
DarkHorse 1.1.1   1   100100
KingsRow 1.21     0  0    99
Cake 1.89f        0  0  0
```

Another member of the forum played [a round robin of six engines](https://damforum.nl/viewtopic.php?p=152616#p152616) at 2 seconds a
move, from all 156 ballots of 3 moves. Every engine meets every other one, here with five of them:

```bat
cutechess-cli ^
  -engine conf="KingsRow 1.21" -engine conf="Dark Horse 1.1.1" -engine conf="Cake 1.89k" ^
  -engine conf="GUI NN 2.4" -engine conf="CST" ^
  -each st=2 timemargin=100 option.book=0 -variant checkers ^
  -openings file=extensions/draughts/openings/checkers/3-move.epd format=epd ^
  -games all -repeat -pgnout match.pdn
```

**As in a tournament of people**, where a ballot is drawn for each round and everyone plays it with both colors:

```bat
cutechess-cli ^
  -engine conf="KingsRow 1.21" -engine conf="Dark Horse 1.2" -engine conf="Cake 1.89k" -engine conf="GUI NN 2.4" ^
  -each tc=15:00+5 -variant checkers ^
  -openings file=extensions/draughts/openings/checkers/3-move.epd format=epd order=random policy=round ^
  -games 2 -pgnout tournament.pdn
```

**What is different**

- An engine does not get the settings that it has in CheckerBoard. Give those that matter in the command. CheckerBoard keeps
  its own.
- CheckerBoard ends a game when an engine calls it a draw, and with early game adjudication also when it calls it won or lost. Cute
  Chess does not ask the engine, so games are longer and a mistake in a won ending counts.
- CheckerBoard stops a game after 300 moves of both sides together, or 200 with early game adjudication, and its result is unknown.
  `-maxmoves 150` stops it there too, but as a draw.
- CheckerBoard lets an engine go on when its time is over. Here it loses the game. `timemargin=100` lets it go 100 milliseconds over.
- With `-concurrency 4` four games at a time use four times the memory.
- The file `match.pdn` of CheckerBoard still counts: `matchreport` takes it together with new ones, for one list of ratings.
  In checkers its 1-0 is a win for black, and `matchreport` knows that. It takes a match from a PDN file of start positions
  for one of checkers, as CheckerBoard doesn't write which game it was.

## From Hub

**The engine.** The first two lines of `hub.ini` become an engine in `engines.json`. The words after the program are its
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

**The other settings**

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

**The engines.** The two parts `[Engine]` of `tmgr.ini` become engines in `engines.json`, as for [Hub](#from-hub). Every `set-param` can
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

**The match**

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

The `tmgr.ini` that comes with Tmgr, as one command, without the settings of the engines:

```bat
cutechess-cli ^
  -engine conf="KingsRow" -engine conf="Scan 3.1" ^
  -each tc=75/30 -variant international -maxmoves 75 ^
  -openings file=extensions/draughts/openings/international/2move_ballots.pdn format=pgn ^
  -draw movenumber=40 movecount=5 score=7 ^
  -games all -repeat -rounds 13 -pgnout match.pdn
```

A round is all 79 openings with both colors, 158 games. The 2,000 games of that `tmgr.ini` are almost 13 rounds, and 13 whole ones
are 2,054 games.

**What is different**

- Scores are in hundredths of a man, so 0.07 in Tmgr is 7 here. `-draw` and `-resign` are for the whole match, and not for each engine.
  A draw needs a low score from both.
- An engine whose clock runs out loses the game. Tmgr looks at the position, and may give a draw or a win. `timemargin=100` lets
  an engine go 100 milliseconds over.
- `-maxmoves` makes every game that is too long a draw, whatever the scores and the databases say.
- The rules for a draw are those of the FMJD, all of them. Besides three times the same position and 25 moves with kings only,
  there are the 16 and the 5 moves for endings with a few kings.
- A program with DamExchange plays in Cute Chess to the end of the match. In Tmgr it can play through a bridge, but KingsRow ends
  a game itself, with a claim instead of a move. Tmgr has no answer to that, and stops the match without counting the game.

## From a match over DamExchange

Two programs with windows, such as KingsRow and Dragon, play each other without anything between them, where one asks for the games
and the other accepts them. With Cute Chess between the two you get the score, one PDN file and a check of each move, and the
opponent can be any engine, with or without a window.

| KingsRow | Cute Chess |
|---|---|
| "Wait for DXP connection" | `-engine name=KingsRow proto=dxp cmd=localhost:27531` |
| "Make DXP connection", "Start match" | `-engine name=KingsRow proto=dxp cmd=localhost:27531 arg=initiator` |

[The guide](guide.md#other-programs-with-damexchange) has the whole command for both, and what must be the same in the two programs.
