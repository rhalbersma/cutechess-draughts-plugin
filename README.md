# Draughts for Cute Chess

[![Project Status: WIP](https://www.repostatus.org/badges/latest/wip.svg)](https://www.repostatus.org/#wip)
[![License](https://img.shields.io/badge/license-Boost-blue.svg)](https://opensource.org/licenses/BSL-1.0)
[![Language](https://img.shields.io/badge/language-C++-blue.svg)](https://isocpp.org/)
[![Standard](https://img.shields.io/badge/c%2B%2B-23-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B#Standardization)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/rhalbersma/cutechess-draughts-extension/badge)](https://scorecard.dev/viewer/?uri=github.com/rhalbersma/cutechess-draughts-extension)

An extension with which [Cute Chess](https://github.com/cutechess/cutechess) plays matches between draughts and checkers
engines. Cute Chess runs the match, keeps the clocks and does the statistics; the extension knows the games.

It is under construction, and there is no release yet. It needs a Cute Chess that can load extensions, which for now is the
branch [draughts](https://github.com/rhalbersma/cutechess/tree/draughts) of a fork.

[The manual](https://rhalbersma.github.io/cutechess-draughts-extension/) has each command for the Command Prompt, PowerShell and bash, with a button to copy it. A release has it
too, in `manual\index.html`. It is made of the files here: [the guide](doc/guide.md) says how to play
a match, and for who knows the matches of CheckerBoard, Hub or Tmgr, [this](doc/migration.md) has the same ones here.

| Folder | What is in it |
|---|---|
| `referee` | the program that knows the rules. It is added to a release |
| `protocols` | the bridges, with which Cute Chess speaks UCI and an engine its own protocol |
| `engines` | `catalog.json`, the engines that `cutechess-cli -install` installs from the websites of their authors |
| `manual` | the manual. It is added to a release |
| `openings` | ballots to start games from, for several variants |
| `unrar` | UnRAR, with which `-install` unpacks Kallisto. It is added to a release, with its own license |

A release has `matchreport` too, with which BayesElo makes ratings from the games of matches.

## Protocols

| In Cute Chess | For | Through |
|---|---|---|
| `proto=hub` | engines that speak [Hub](https://github.com/rhalbersma/hub) | `hub_to_uci_bridge` |
| `proto=cb` | engines for [CheckerBoard](https://github.com/eygilbert/CheckerBoard), of 32 or 64 bits | `cb_to_uci_bridge` or `cb-32_to_uci_bridge` |
| `proto=dxp` | a program with DamExchange, whether it waits for a connection or makes one, and Dam 2.2 | `dxp_to_uci_bridge`, and `dam-v2.2_to_uci_bridge` for Dam |

`dxp_to_hub_bridge` is not for Cute Chess: with it, [Tmgr](doc/migration.md#a-program-with-damexchange-in-tmgr) and other programs for
Hub can play against a program with DamExchange.

The rules, and what speaks to engines for CheckerBoard and with DamExchange, come from [ludi-dctl](https://github.com/rhalbersma/ludi-dctl).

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

## Continuous Integration

We continuously test the stable, qualification, and development branches of the
major [C++23](https://wg21.link/N4950) toolchains (compilers and standard
libraries) in both Debug and Release mode:

<!-- cpp-ci: begin of what renders from .github/cpp-ci.toml -->

| Platform | Compiler | Standard Library | Stable | Qualification | Development | Status |
| :------- | :------- | :--------------- | :----- | :------------ | :---------- | :----- |
| Linux | GCC | libstdc++ | 15 | 16 | 17-SVN | [![GCC](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/gcc.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/gcc.yml) |
| Windows | MinGW | libstdc++ | 15 | 16 | — | [![MinGW](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/mingw.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/mingw.yml) |
| Linux | Clang | libstdc++ | 22 (libstdc++ 15) | 23 (libstdc++ 16) | 24-SVN (libstdc++ 17-SVN) | [![Clang](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/clang.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/clang.yml) |
| Linux | Clang | libc++ | 22 | 23 | 24-SVN | [![Clang libc++](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/clang-libc%2B%2B.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/clang-libc%2B%2B.yml) |
| macOS | Apple Clang | libc++ | 17.0.0 (Xcode 16.4) | 21.0.0 (Xcode 26.6) | — | [![Apple Clang](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/apple-clang.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/apple-clang.yml) |
| Windows | Clang-CL | MSVC | 19.1.5 (VS 2022) | 20.1.8 (VS 2026) | 20.1.8 (VS 2026-Preview) | [![Clang-CL](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/clang-cl.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/clang-cl.yml) |
| Windows | MSVC | MSVC | 2022 | 2026 | 2026-Preview | [![MSVC](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/msvc.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/msvc.yml) |

<!-- cpp-ci: end of what renders from .github/cpp-ci.toml -->

[CONTRIBUTING.md](CONTRIBUTING.md#the-ci-matrix) says what each channel is, and which legs run beyond the table.

Beyond the compilers, CI holds the coverage of the bridge at 100%, runs the sanitizers, analyzes the code with
Clang-Tidy, MSVC's `/analyze` and CodeQL, and plays matches on Windows with the package itself:

[![Coverage](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/coverage.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/coverage.yml)
[![Sanitizers](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/sanitizers.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/sanitizers.yml)
[![Clang-Tidy](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/clang-tidy.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/clang-tidy.yml)
[![MSVC-Analyze](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/msvc-analyze.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/msvc-analyze.yml)
[![CodeQL](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/codeql.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/codeql.yml)
[![Package](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/package.yml/badge.svg)](https://github.com/rhalbersma/cutechess-draughts-extension/actions/workflows/package.yml)

## License

<pre>
         Copyright Rein Halbersma 2027.
Distributed under the <a href="http://www.boost.org/users/license.html">Boost Software License, Version 1.0</a>.
   (See accompanying file LICENSE_1_0.txt or copy at
         <a href="http://www.boost.org/LICENSE_1_0.txt">http://www.boost.org/LICENSE_1_0.txt</a>)
</pre>

The engines are not part of this package, and have the conditions of their authors. Who made the openings is in the
`COPYRIGHT.txt` of each folder.
