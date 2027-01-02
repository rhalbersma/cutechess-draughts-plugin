# Examples

The four kinds of matches between engines. Each is one command, with after it the command for the report.

| Kind | Between |
|---|---|
| [Self-play](#self-play) | two versions of your engine, until it is clear whether the new one is better |
| [A match](#a-match) | two engines |
| [A gauntlet](#a-gauntlet) | one engine against each of the others |
| [A round robin](#a-round-robin) | every engine against every other one |

Most of them are matches that were really played, with their results.

## Self-play

Your new version against the old one, until it is clear whether it is better: `-sprt`. That is self-play, and how
[fishtest](https://github.com/official-stockfish/fishtest) tests each change of Stockfish. Such a test is one-sided: you keep the new
version only if it is stronger, and whether it is weaker or just as strong doesn't matter.

Fishtest plays two tests after each other. The first one is at 10 seconds and 0.1 second a move, with 16 MB for the hash table and one
thread:

```bat
cutechess-cli ^
  -variant international ^
  -engine name=New cmd=C:/engines/new/scan.exe dir=C:/engines/new ^
  -engine name=Old cmd=C:/engines/old/scan.exe dir=C:/engines/old ^
  -each proto=hub arg=hub tc=10+0.1 ^
    option.threads=1 option.tt-size=20 option.book=false ^
  -openings file=extensions/draughts/openings/international/3-move.epd format=epd order=random ^
  -games 2 -repeat -rounds 20000 ^
  -sprt elo0=0 elo1=10 alpha=0.05 beta=0.05 model=normalized pairs=true ^
  -concurrency 4 ^
  -pgnout selfplay.pdn
```

Only a version that passes goes on to the second one. That's the same command with `tc=60+0.6` and 64 MB, which is `option.tt-size=22` for
Scan. It shows whether the gain is still there with more time.

What is in the command:

| Part | Meaning |
|---|---|
| `-engine name=New` | the new version comes first: the test is whether the first engine is stronger |
| `-games 2 -repeat` | pairs of games, from the same start position with both colors |
| `-rounds 20000` | at most 20,000 pairs. Nearly always the test ends long before |
| `elo0=0 elo1=10` | no gain, or a gain of 10. In between, either answer can come out |
| `alpha=0.05 beta=0.05` | at most 5% chance to take a version that gains nothing, and at most 5% to miss one that gains 10 |
| `model=normalized` | those numbers are normalized Elo, so the many draws of draughts don't make the test longer |
| `pairs=true` | it counts pairs of games, as fishtest does, so a start position that is good for one color doesn't matter |
| `-concurrency 4` | four games at a time. Take no more than your computer has cores |

After each game Cute Chess shows the score. This is how a trial ended, in Frisian draughts, where fewer games are draws. Both engines were
Scan 3.1, but Old had only a third of the time:

```text
Score of New vs Old: 124 - 26 - 90  [0.704] 240
Elo difference: 150.7 +/- 35.8, LOS: 100.0 %, DrawRatio: 37.5 %
SPRT: llr 2.95 (100.1%), lbound -2.94, ubound 2.94 - H1 was accepted
```

`H1 was accepted`: New is stronger. With `H0 was accepted` you keep the old version. The `llr` starts at 0, and the test ends when it gets
to one of the bounds. A difference as large as this one shows after a few hundred games, and that of one good idea takes thousands.

The smaller the gain that you look for, the more games it takes:

| `elo0` and `elo1` | Games, if the gain is `elo1` or nothing | Halfway, where it takes longest |
|---|---|---|
| 0 and 20 | 1,600 | 2,600 |
| 0 and 10 | 6,400 | 10,000 |
| 0 and 5 | 26,000 | 42,000 |
| 0 and 2 | 160,000 | 260,000 |

Those are averages. Fishtest has many computers, and so it uses smaller bounds than you would at home:

| Test | In fishtest | Here |
|---|---|---|
| a change that should gain, short games | `<0.00,2.00>` | `elo0=0 elo1=2` |
| a change that should gain, long games | `<0.50,2.50>` | `elo0=0.5 elo1=2.5` |
| simpler code, which must not lose | `<-1.75,0.25>` | `elo0=-1.75 elo1=0.25` |

And this is what it says about [a change that passed both](https://github.com/official-stockfish/Stockfish/pull/7573), on 1 January 2027:

```text
Passed STC:
LLR: 2.95 (-2.94,2.94) <0.00,2.00>
Total: 36864 W: 9340 L: 9040 D: 18484
Ptnml(0-2): 26, 4064, 9966, 4336, 40

Passed LTC:
LLR: 2.94 (-2.94,2.94) <0.50,2.50>
Total: 50910 W: 13057 L: 12724 D: 25129
Ptnml(0-2): 1, 5108, 14908, 5433, 5
```

STC and LTC are the short and the long time. `Ptnml` counts the pairs of games with 0, ½, 1, 1½ and 2 points.

A test that stops as soon as it has an answer shows too large a gain on average. So use `-sprt` to decide, and a match with a fixed number of
games to know how large the gain is. That's the same command without `-sprt`, and with for example `-rounds 2253`. The author of Dark
Horse did that with versions 1.2 and 1.1.1, from all 2,253 ballots with 11 men:

```bat
extensions\draughts\matchreport selfplay.pdn | bayeselo
```

```text
Name                   W      L      D
Dark Horse 1.2       113     81   4312
Dark Horse 1.1.1      81    113   4312
Elo difference: 2.5 +/- 2.1, nElo: 11.9 +/- 10.1, LOS: 98.9 %

Rank Name               Elo    +    - games score oppo. draws
   1 Dark Horse 1.2       1    1    1  4506   50%    -1   96%
   2 Dark Horse 1.1.1    -1    1    1  4506   50%     1   96%
                  Da Da
Dark Horse 1.2       98
Dark Horse 1.1.1   1
```

## A match

Two engines, all start positions, each with both colors: `-games all -repeat`.

In 2026 the author of Dark Horse had version 1.2 play
[KingsRow 1.21 from all 2,253 drawn ballots with 11 men](https://damforum.nl/viewtopic.php?p=153765#p153765). That was at 0.1 seconds
a move, with one thread, 128 MB for the hash table, 512 MB for a database of 8 pieces, and no opening book:

```bat
cutechess-cli ^
  -variant checkers ^
  -engine conf="Dark Horse 1.2" ^
  -engine conf="KingsRow 1.21" ^
  -each st=0.1 timemargin=100 ^
    option.searchthreads=1 option.hashsize=128 option.book=0 ^
    option.enable_wld=1 option.max_dbpieces=8 option.dbmbytes=512 option.dbpath=C:\databases ^
  -openings file=extensions/draughts/openings/checkers/11-man.epd format=epd ^
  -games all -repeat ^
  -pgnout match.pdn
```

```bat
extensions\draughts\matchreport match.pdn | bayeselo
```

Of that match only the totals were published. This is the report for those:

```text
Name                 W      L      D
Dark Horse 1.2     201     17   4288
KingsRow 1.21       17    201   4288
Elo difference: 14.2 +/- 2.2, nElo: 65.6 +/- 10.1, LOS: 100.0 %

Rank Name             Elo    +    - games score oppo. draws
   1 Dark Horse 1.2     6    1    1  4506   52%    -6   95%
   2 KingsRow 1.21     -6    1    1  4506   48%     6   95%
                Da Ki
Dark Horse 1.2    100
KingsRow 1.21    0
```

The difference is well outside its margin: Dark Horse is stronger here.

### More rounds

The same start positions again: `-rounds 2`.

In 2004 the authors of KingsRow and Cake had their engines play
[all 156 ballots of 3 moves four times](http://edgilbert.org/EnglishCheckers/MatchAnnounce.htm), which is 2 rounds of all ballots with
both colors. That was at 1 minute a move, and with their own opening books. With the engines of today:

```bat
cutechess-cli ^
  -variant checkers ^
  -engine conf="Cake 1.89k" ^
  -engine conf="KingsRow 1.21" ^
  -each st=60 ^
    option.book=3 ^
  -openings file=extensions/draughts/openings/checkers/3-move.epd format=epd ^
  -games all -repeat -rounds 2 ^
  -pgnout match.pdn
```

```bat
extensions\draughts\matchreport match.pdn | bayeselo
```

The report for [the 624 games of 2004](http://edgilbert.org/EnglishCheckers/downloads/kr-cake-match.zip), from the PDN files that
CheckerBoard wrote:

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

The margins are larger than the differences, so those 624 games don't tell which one was better. One after the other they took over
5 days. Harder ballots, a short time and no opening books leave fewer draws, and so a match tells more.

### As in the Superfinal of TCEC

The [Top Chess Engine Championship](https://tcec-chess.com/) is played with Cute Chess too. In
[its rules](https://wiki.chessdom.org/Rules) the Superfinal is a match of 100 games at 2 hours and 12 seconds a move: 50 openings that
favor one side, each with both colors, one game at a time. For checkers, with the 11-man ballots as those openings:

```bat
cutechess-cli ^
  -variant checkers ^
  -engine conf="KingsRow 1.21" ^
  -engine conf="Dark Horse 1.2" ^
  -each tc=120:00+12 ^
    option.book=0 ^
  -openings file=extensions/draughts/openings/checkers/11-man.epd format=epd order=random ^
  -games 2 -repeat -rounds 50 ^
  -pgnout superfinal.pdn
```

TCEC also ends a game as a draw when few pieces are left and both engines see no advantage. Here the games are played to the end.

## A gauntlet

One engine against each of the others: `-tournament gauntlet`. The first one in the command is the one that plays all others. Two
engines play all their games before the next two start.

Dark Horse 1.2 also played three engines from the same 2,253 ballots, at 0.01 seconds a move. In CheckerBoard those are three matches,
and here it is one command:

```bat
cutechess-cli ^
  -variant checkers ^
  -tournament gauntlet ^
  -engine conf="Dark Horse 1.2" ^
  -engine conf="Dark Horse 1.1.1" ^
  -engine conf="KingsRow 1.21" ^
  -engine conf="Cake 1.89f" ^
  -each st=0.01 timemargin=100 ^
    option.searchthreads=1 option.hashsize=16 option.book=0 ^
    option.enable_wld=1 option.max_dbpieces=8 option.dbmbytes=2048 option.dbpath=C:\databases ^
  -openings file=extensions/draughts/openings/checkers/11-man.epd format=epd ^
  -games all -repeat ^
  -pgnout match.pdn
```

```bat
extensions\draughts\matchreport match.pdn | bayeselo
```

The report for the totals of those three matches:

```text
Name                   W      L      D
Dark Horse 1.2      1461    129  11928
Dark Horse 1.1.1      81    113   4312
KingsRow 1.21         31    545   3930
Cake 1.89f            17    803   3686

Rank Name               Elo    +    - games score oppo. draws
   1 Dark Horse 1.2      16    1    1 13518   55%    -5   88%
   2 Dark Horse 1.1.1    14    2    2  4506   50%    16   96%
   3 KingsRow 1.21      -11    1    1  4506   44%    16   87%
   4 Cake 1.89f         -19    1    1  4506   41%    16   82%
                  Da Da Ki Ca
Dark Horse 1.2       98100100
Dark Horse 1.1.1   1   100100
KingsRow 1.21      0  0    99
Cake 1.89f         0  0  0
```

## A round robin

Every engine against every other one, which Cute Chess does by itself with more than two engines.

Another member of the forum played [a round robin of six engines](https://damforum.nl/viewtopic.php?p=152616#p152616) at 2 seconds a
move, from all 156 ballots of 3 moves, with opening books and large databases:

```bat
cutechess-cli ^
  -variant checkers ^
  -engine conf="KingsRow 1.21" ^
  -engine conf="Dark Horse 1.1.1" ^
  -engine conf="Cake 1.89k" ^
  -engine conf="GuiNN 2.4" ^
  -engine conf="CST" ^
  -engine conf="Colossus 2026b" ^
  -each st=2 timemargin=100 ^
    option.book=3 ^
  -openings file=extensions/draughts/openings/checkers/3-move.epd format=epd ^
  -games all -repeat ^
  -pgnout match.pdn
```

```bat
extensions\draughts\matchreport match.pdn | bayeselo
```

The report for the totals of those six engines:

```text
Name                   W      L      D
KingsRow 1.21        172      0   1388
Dark Horse 1.1.1     156      1   1403
Cake 1.89k           146      0   1414
GuiNN 2.4            138     10   1412
CST                  135     47   1378
Colossus 2026b         0    689    871

Rank Name               Elo    +    - games score oppo. draws
   1 KingsRow 1.21        6    1    1  1560   56%    -1   89%
   2 Dark Horse 1.1.1     5    1    1  1560   55%    -1   90%
   3 Cake 1.89k           5    1    1  1560   55%    -1   91%
   4 GuiNN 2.4            4    1    1  1560   54%    -1   91%
   5 CST                  2    1    1  1560   53%     0   88%
   6 Colossus 2026b     -22    1    0  1560   28%     4   56%
```

The forum has the wins and losses of each engine, but not against which other one. That hardly matters for these ratings: each
division of the games that was tried gives the same ones.

### As in the Premier Division of TCEC

The two engines for the Superfinal come from the Premier Division: 8 engines, which play each other 4 times with both colors, at 1 hour
and 6 seconds a move. That's 224 games. With 8 engines for checkers that `-install` has:

```bat
cutechess-cli ^
  -variant checkers ^
  -engine conf="KingsRow 1.21" ^
  -engine conf="Dark Horse 1.2" ^
  -engine conf="Cake 1.89k" ^
  -engine conf="Cake 1.81" ^
  -engine conf="GuiNN 2.4" ^
  -engine conf="Kallisto Checkers 1.13" ^
  -engine conf="Simple Checkers 1.14" ^
  -engine conf="Easy Checkers 1.0" ^
  -each tc=60:00+6 ^
    option.book=0 ^
  -openings file=extensions/draughts/openings/checkers/11-man.epd format=epd order=random ^
  -games 2 -repeat -rounds 4 ^
  -pgnout premier.pdn
```

### With drawn ballots

As people play: a ballot is drawn for each round, and all play it with both colors. That is `order=random policy=round` after the
file, and `-games 2`. This one has 10 rounds:

```bat
cutechess-cli ^
  -variant checkers ^
  -engine conf="KingsRow 1.21" ^
  -engine conf="Dark Horse 1.2" ^
  -engine conf="Cake 1.89k" ^
  -engine conf="GuiNN 2.4" ^
  -each tc=15:00+5 ^
  -openings file=extensions/draughts/openings/checkers/3-move.epd format=epd order=random policy=round ^
  -games 2 -rounds 10 ^
  -pgnout tournament.pdn
```

```bat
extensions\draughts\matchreport tournament.pdn | bayeselo
```

Its report looks like that of a round robin. 10 rounds with four engines are 120 games, which is far too few to tell good engines apart.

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
few games neither means much.

- Have both engines play both colors. By default BayesElo gives White 33 Elo more, and expects as few draws, as in chess. The commands
  of `matchreport` have it estimate both from the games, and it can only tell the color from the engine if each engine had both.
- The last table is the chance, in percent, that the engine of that row is stronger than the one of that column.
