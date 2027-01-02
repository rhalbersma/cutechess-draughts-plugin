# Draughts for Cute Chess

[Cute Chess](https://cutechess.com/) is a set of tools for working with chess engines, on Windows, Linux and macOS. This extension
makes it play draughts and checkers.

**You no longer have to write your own tournament manager.** Write an engine that speaks Hub, CheckerBoard, DamExchange or UCI, and
everything around it is there: matches, gauntlets and round robins, clocks, openings, several games at a time, game files, ratings, and
the kind of test by which Stockfish decides on each change. Chess has used Cute Chess for years, and here it works for all
[variants of draughts](#variants).

## Cute Chess

Cute Chess consists of:

- `cutechess`, a program with a board and windows;
- `cutechess-cli`, a command line program that plays matches between engines;
- a library that both are made with.

It has been developed since 2008, by Ilari Pihlajisto, Arto Jonsson and
[contributors](https://github.com/cutechess/cutechess/graphs/contributors), and is
[free software](https://github.com/cutechess/cutechess). This extension works with `cutechess-cli`.

## What `cutechess-cli` does

You give it the engines, the time and the number of games in one command, and it plays them without anyone at the board:

- **Matches and tournaments:** two engines, a gauntlet, a round robin or a knockout, with more than one game at a time if you want.
- **Clocks:** a time for the game, for a number of moves or for each move, with or without an increment. An engine
  that is too late loses.
- **Openings:** each game starts from a position in a file, and two engines can play each of them with both colors.
- **Settings:** the hash table, threads and every other option of an engine, for one engine or for all.
- **Results:** a file with all games, the score, the Elo difference with its margin, and SPRT, a test that stops the match as
  soon as it is clear whether a change made an engine stronger.

What it knows about the game itself is chess and many of its variants, and the engines must speak UCI or Xboard.

## What this extension adds

An extension can teach Cute Chess another game. It is a folder with programs and files, and this one has
all that is special about draughts:

| Part | For chess | For draughts, from this extension |
|---|---|---|
| Rules | in Cute Chess | the referee, a program that Cute Chess asks for the legal moves and the result |
| Protocols | UCI and Xboard | bridges to Hub, CheckerBoard and DamExchange |
| Openings | files that you find yourself | ballots for international draughts, checkers and other variants |
| Engines | those that you have | a list of them, which `cutechess-cli -install` installs from the websites of their authors |
| Ratings | from the file with games | `matchreport`, with which [BayesElo](https://www.remi-coulom.fr/Bayesian-Elo/) makes them from PDN files |

So a match goes like this:

```text
                 cutechess-cli
     tournament, clocks, openings, statistics
        |                |                |
   Hub bridge         referee     CheckerBoard bridge
        |           knows the rules       |
      engine                            engine
```

All else is that of Cute Chess, and works the same for draughts as for chess. What you know of matches between chess engines, and
[the documentation](https://github.com/cutechess/cutechess/tree/master/docs) of its options, you can use here.

The Cute Chess of its authors can't load extensions yet. Until it can, use
[the version that goes with this extension](https://github.com/rhalbersma/cutechess/tree/draughts). There are packages of both for
Windows.

- [Installation](installation.md): Cute Chess, the extension and engines, up to a first match
- [Examples](examples.md): self-play, a match, a gauntlet and a round robin
- [Migration](migration.md): what you did in CheckerBoard, DamExchange, Hub or Tmgr, and how you do it here

## Protocols

| In Cute Chess | For | Through |
|---|---|---|
| `proto=hub` | engines that speak [Hub](https://github.com/rhalbersma/hub) | `hub_to_uci_bridge` |
| `proto=cb` | engines for [CheckerBoard](https://github.com/eygilbert/CheckerBoard), of 32 or 64 bits | `cb_to_uci_bridge` or `cb-32_to_uci_bridge` |
| `proto=dxp` | a program with DamExchange, whether it waits for a connection or makes one, and Dam 2.2 | `dxp_to_uci_bridge`, and `dam-v2.2_to_uci_bridge` for Dam |

`dxp_to_hub_bridge` is not for Cute Chess: with it, [Tmgr](migration.md#a-match-in-tmgr), [Hub](migration.md#by-hand-in-hub) and other programs for
Hub can play against a program with DamExchange.

## Variants

`international`, `killer`, `frisian` and `frysk` on 10x10, and `checkers`, `italian`, `pool`, `spanish`, `russian`,
`brazilian`, `czech` and `thai` on 8x8. Each also has a `-giveaway` and a `-breakthrough`, such as `checkers-giveaway`.

`cutechess-cli -install` has engines for these, from the websites of their authors:

| Variant | Engines |
|---|---|
| `international` | Scan, KingsRow International, Pandora, AnaDam, Tavola, Dam 2.2 |
| `international-giveaway` | Scan |
| `international-breakthrough` | Scan |
| `killer` | Scan |
| `frisian` | Scan, Run Fryske |
| `checkers` | Cake 1.89k and 1.81, KingsRow, GuiNN, Dark Horse, Simple Checkers, Easy Checkers, Kallisto Checkers |
| `checkers-giveaway` | Suicidal Cake, Kallisto Checkers Losers |
| `checkers-breakthrough` | Kingscourt Cake |
| `italian` | KingsRow Italian, Dama Italiana |
| `pool` | Kallisto |
| `russian` | Kallisto, KestoG, Marinochka |
| `russian-giveaway` | Kallisto Losers |
| `brazilian` | Kallisto |

All of them run on Windows. Scan, Pandora and AnaDam have a version for Linux too, and Scan one for macOS.
