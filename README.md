# Draughts for Cute Chess

[![Project Status: WIP](https://www.repostatus.org/badges/latest/wip.svg)](https://www.repostatus.org/#wip)
[![License](https://img.shields.io/badge/license-Boost-blue.svg)](https://opensource.org/licenses/BSL-1.0)
[![Language](https://img.shields.io/badge/language-C++-blue.svg)](https://isocpp.org/)
[![Standard](https://img.shields.io/badge/c%2B%2B-23-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B#Standardization)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/rhalbersma/cutechess-draughts-extension/badge)](https://scorecard.dev/viewer/?uri=github.com/rhalbersma/cutechess-draughts-extension)

An extension with which [Cute Chess](https://cutechess.com/) plays matches between draughts and checkers engines: 12 variants, each
also as giveaway and as breakthrough, and engines for Hub, CheckerBoard and DamExchange. Cute Chess runs the match, keeps the clocks
and does the statistics; the extension knows the games. So nobody has to write a tournament manager for draughts anymore.

It is under construction, and there is no release yet. It needs a Cute Chess that can load extensions, which for now is the
branch [draughts](https://github.com/rhalbersma/cutechess/tree/draughts) of a fork.

**[Read the manual](https://rhalbersma.github.io/cutechess-draughts-extension/)**, which has each command for the
Command Prompt, PowerShell and bash, with a button to copy it. A release has it too, in `manual\index.html`. It is made of the files here:

- [Introduction](doc/index.md): what Cute Chess is, what this extension adds to it, and the variants and engines
- [Installation](doc/installation.md): Cute Chess, the extension and engines
- [Examples](doc/examples.md): self-play, a match, a gauntlet and a round robin
- [Migration](doc/migration.md): what you did in CheckerBoard, DamExchange, Hub or Tmgr, and how you do it here

| Folder | What is in it |
|---|---|
| `referee` | the program that knows the rules. It is added to a release |
| `protocols` | the bridges, with which Cute Chess speaks UCI and an engine its own protocol |
| `engines` | `catalog.json`, the engines that `cutechess-cli -install` installs from the websites of their authors |
| `manual` | the manual. It is added to a release |
| `openings` | ballots to start games from, for several variants |
| `unrar` | UnRAR, with which `-install` unpacks Kallisto. It is added to a release, with its own license |

A release has `matchreport` too, with which BayesElo makes ratings from the games of matches.

The rules, and what speaks to engines for CheckerBoard and with DamExchange, come from
[ludi-dctl](https://github.com/rhalbersma/ludi-dctl).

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
