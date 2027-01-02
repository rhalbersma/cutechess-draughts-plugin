# Contributing to cutechess-draughts-extension

## Workflow

- **A variant** belongs in [ludi-dctl](https://github.com/rhalbersma/ludi-dctl) and
  [ludi-dref](https://github.com/rhalbersma/ludi-dref). Here only the table in [README.md](README.md) changes.
- **An engine** gets an entry in `engines/catalog.json`, with the website of its author, and a download from there with
  its SHA-256. An engine is never added to this repository or to a release.
- **Openings** go in a folder under `openings/`, with who made them in its `COPYRIGHT.txt`.
- **A change to the bridge** comes with a test under `test/src/`. `bridge.cpp` tests what it says with no engine at all,
  and `session.cpp` starts the program with the engine of `test/program/`.

## What a change must satisfy

- **Every compiler and platform passes.** See the table in [README.md](README.md#continuous-integration).
- **Line and branch coverage stay at 100%** for the headers under `protocols/`. The code for Windows alone is not
  measured: the Package workflow plays matches with it.
- **`clang-tidy` is clean**, with the checks in [`.clang-tidy`](.clang-tidy), and so are the sanitizers, CodeQL and
  MSVC's `/analyze`.
- **`clang-format` is clean**, with [`.clang-format`](.clang-format). [CLAUDE.md](CLAUDE.md) says how the code reads.
- **The stubs render.** The workflows other than `package.yml` are stubs that call
  [cpp-ci](https://github.com/rhalbersma/cpp-ci), rendered from [`.github/cpp-ci.toml`](.github/cpp-ci.toml). Edit the
  manifest, never a stub, and render:

```sh
python3 -I "$(tools/cpp-ci.sh)/.github/actions/audit/stubs.py" --write
```

- **The package plays.** The [Package workflow](.github/workflows/package.yml) makes the zip file for Windows, puts it in
  a Cute Chess, installs engines from the catalog and plays matches through every protocol.

## The CI matrix

**Stable** is the established release of a compiler, **qualification** the newest release still being qualified, and
**development** the current development branch. The README records the versions. Beyond the table there is a release
against libstdc++ with `_GLIBCXX_ASSERTIONS`, and one in libc++'s fast hardening mode.

## Building and testing locally

It takes a C++23 compiler, CMake 4.2, and Boost with Boost.Test. CMake fetches ludi-dref and what that needs. On Ubuntu
24.04 [`tools/setup-toolchain.sh`](tools/setup-toolchain.sh) installs all that CI builds with. Name the compiler, as the
default `c++` there is GCC 13:

```sh
tools/setup-toolchain.sh
CXX=g++-15 cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

Before a push, [`tools/ci-local.sh`](tools/ci-local.sh) runs the Linux legs of CI; `--quick` runs the short ones, and
`--list` shows them all. To play with the result, put the programs in an extension folder as the README has it, in the folder
`extensions` beside `cutechess-cli`, and run `test/package.py`, which says at its top what it expects.

## License

By contributing, you agree that your contributions will be licensed under the
[Boost Software License, Version 1.0](LICENSE_1_0.txt), the same license that covers the rest of this repository.
