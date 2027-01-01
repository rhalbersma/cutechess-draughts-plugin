# Draughts for Cute Chess

A plug-in with which [Cute Chess](https://github.com/cutechess/cutechess) plays matches between draughts and checkers
engines. Cute Chess runs the match, keeps the clocks and does the statistics; the plug-in knows the games.

It is under construction, and there is no release yet. It needs a Cute Chess that can load plug-ins, which for now is the
branch [plugins](https://github.com/rhalbersma/cutechess/tree/plugins) of a fork.

| Folder | What is in it |
|---|---|
| `referee` | `dref`, which knows the rules, from [ludi-dref](https://github.com/rhalbersma/ludi-dref). It is added to a release |
| `protocols` | the bridges, with which Cute Chess speaks UCI and an engine its own protocol |
| `engines` | `catalog.json`, the engines that are known to work, each with the website of its author |
| `openings` | ballots to start games from, for several variants |

## Protocols

| In Cute Chess | For | Through |
|---|---|---|
| `proto=hub` | engines that speak [Hub](https://github.com/rhalbersma/hub) | `hub_to_uci_bridge` |
| `proto=cb` | engines for [CheckerBoard](https://github.com/eygilbert/CheckerBoard), of 32 or 64 bits | `cb_to_hub_bridge` or `cb-32_to_hub_bridge` too |
| `proto=dxp` | a program that waits for a DamExchange connection, or Dam 2.2 | `dxp_to_hub_bridge` too, and `dam-v2.2_to_hub_bridge` for Dam |

The bridges for CheckerBoard and DamExchange come from [ludi-dctl](https://github.com/rhalbersma/ludi-dctl).

## Variants

`international`, `killer`, `frisian` and `frysk` on 10x10, and `checkers`, `italian`, `pool`, `spanish`, `russian`,
`brazilian`, `czech` and `thai` on 8x8. Each also has a `-giveaway` and a `-breakthrough`, such as `checkers-giveaway`.

## License

GNU General Public License, version 3 or later: see [COPYING](COPYING). The engines are not part of this package, and have
the conditions of their authors. Who made the openings is in the `COPYRIGHT.txt` of each folder.
