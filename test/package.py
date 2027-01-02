#!/usr/bin/env python3
"""
Plays short matches with the extension as people get it, over each protocol.

usage: package.py CUTECHESS TOOLS

CUTECHESS is the folder of cutechess-cli, with the extension in its folder extensions. The engines of the catalog are installed
there too, by cutechess-cli itself. TOOLS has the examples dxp and dxp_line of ludi-dctl, and the engine ludi_checkers.dll of 32 bits for CheckerBoard.
"""

import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import time

package = pathlib.Path(sys.argv[1]).resolve()
extension = package / "extensions" / "draughts"
tools = pathlib.Path(sys.argv[2]).resolve()
windows = os.name == "nt"
suffix = ".exe" if windows else ""
catalog = [entry for entry in json.loads((extension / "engines" / "catalog.json").read_text())
           if entry["platform"] == ("windows" if windows else "linux")]

# How no game should end, whatever the engines play
bad = re.compile(r"stall|disconnect|illegal|loses on time|warning|error|invalid|doesn't have", re.IGNORECASE)


def run(*arguments, timeout=900):
    print("\n>", *arguments, flush=True)
    done = subprocess.run([package / f"cutechess-cli{suffix}", *map(str, arguments)], cwd=package,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace", timeout=timeout)
    if done.returncode:
        sys.exit(f"{done.stdout}\nended with {done.returncode}")
    return done.stdout


def match(games, *arguments, **keywords):
    output = run(*arguments, "-pgnout", "test.pdn", "-debug", "all", **keywords)
    said = [line for line in output.splitlines() if re.match(r"\d+ [<>]", line)]
    lines = [line for line in output.splitlines() if not re.match(r"\d+ [<>]", line)]
    print("\n".join(lines), flush=True)
    finished = sum(line.startswith("Finished game") for line in lines)
    wrong = [line for line in lines if bad.search(line)]
    if finished != games or wrong:
        # What was said before it went wrong, without the thinking
        at = next((n for n, line in enumerate(output.splitlines()) if bad.search(line) and line in wrong), len(said))
        before = [line for line in output.splitlines()[:at] if line in set(said) and ": info " not in line]
        print("\n".join(line[:300] for line in before[-60:]), flush=True)
        sys.exit(f"{finished} of {games} games; " + "; ".join(wrong))
    return output


def install():
    output = run("-install", extension / "engines" / "catalog.json", timeout=1800)
    print(output, flush=True)
    missing = [entry["id"] for entry in catalog if f"conf=\"{entry['engine']['name']}\"" not in output]
    if missing:
        sys.exit("not installed: " + ", ".join(missing))


def known(name):
    return next(entry for entry in catalog if entry["id"] == name)["engine"]


def engine(name, *more):
    return ["-engine", f"conf={known(name)['name']}", *more]


def hub():
    others = [*engine("tavola"), *engine("kingsrow-international")] if windows else []
    match(12 if windows else 2, *engine("scan"), *engine("anadam"), *others,
          "-each", "tc=3+0.1", "-variant", "international", "-maxmoves", 30, "-games", 2, "-repeat",
          "-openings", f"file={extension}/openings/international/3-move.epd", "format=epd", "order=random")
    match(2, *engine("pandora"), *engine("scan"), "-each", "tc=3+0.1", "-variant", "international", "-maxmoves", 30, "-games", 2)
    if windows:
        match(2, *engine("run-fryske"), *engine("scan"), "-each", "tc=3+0.1",
              "-variant", "frisian", "-maxmoves", 30, "-games", 2)


def checkerboard():
    names = ["cake", "kingsrow", "guinn", "darkhorse"]
    engines = [word for name in names for word in engine(name)]
    match(12, *engines, "-each", "tc=3+0.1", "option.hashsize=64", "-variant", "checkers", "-maxmoves", 30,
          "-games", 2, "-repeat", "-openings", f"file={extension}/openings/checkers/3-move.epd", "format=epd", "order=random")

    # An engine that doesn't start says why.
    alone = package / "alone"
    alone.mkdir(exist_ok=True)
    shutil.copy(next(package.glob("engines/darkhorse-*/DarkHorse*.dll")), alone / "alone.dll")
    output = run("-engine", "name=Alone", "proto=cb", f"cmd={alone / 'alone.dll'}", *engine("cake"),
                 "-each", "tc=3+0.1", "-variant", "checkers", "-debug")
    print(output, flush=True)
    if "cannot load" not in output.split("Could not initialize")[-1]:
        sys.exit("an engine that cannot be loaded doesn't say so")

    # Of 32 bits, which takes the other bridge
    match(2, "-engine", "name=Ludi", "proto=cb", f"cmd={tools / 'ludi_checkers.dll'}", *engine("guinn"),
          "-each", "tc=3+0.1", "-variant", "checkers", "-maxmoves", 30, "-games", 2)

    # The hash size of one KingsRow is not that of another, nor of the next match.
    for _ in range(2):
        output = match(2, *engine("kingsrow", "name=Small", "option.hashsize=64"),
                       *engine("kingsrow", "name=Usual"), "-each", "tc=1+0.1", "-variant", "checkers",
                       "-maxmoves", 10, "-games", 2)
        sizes = re.findall(r"option name hashsize type spin default (\d+)", output)
        print("the hash sizes at the start:", sizes)
        if len(sizes) != 2 or sizes[0] != sizes[1] or sizes[0] == "64":
            sys.exit("an engine has the settings of another")


# Old engines of 32 bits, which think longer than they are told
pairs = (
    ("checkers", "cake-1.81", "simple-checkers"),
    ("checkers", "easy-checkers", "cake"),
    ("checkers-giveaway", "suicidal-cake", "suicidal-cake"),
    ("checkers-breakthrough", "kingscourt-cake", "kingscourt-cake"),
    ("italian", "kingsrow-italian", "dama"),
    ("checkers", "kallisto-checkers", "simple-checkers"),
    ("checkers-giveaway", "kallisto-checkers-losers", "suicidal-cake"),
    ("russian", "kallisto", "kestog"),
    ("russian", "marinochka", "marinochka"),
    ("russian-giveaway", "kallisto-losers", "kallisto-losers"),
    ("pool", "kallisto-pool", "kallisto-pool"),
    ("brazilian", "kallisto-brazil", "kallisto-brazil"),
)


def old_engines(variant, first, second):
    match(2, *engine(first, "name=One"), *engine(second, "name=Other"), "-each", "tc=3+0.3",
          "-variant", variant, "-maxmoves", 30, "-games", 2)


def damexchange():
    bridge = extension / "protocols" / f"dxp_to_hub_bridge{suffix}"
    # The second one is the bridge for Tmgr, which makes an engine for Hub of a program with DamExchange
    for waiting in (("proto=dxp", "cmd=localhost:27531"), ("proto=hub", f"cmd={bridge}", "arg=localhost", "arg=27531")):
        # One program that waits for a game: the engine, and its line to the network, which takes one connection
        down, up = os.pipe(), os.pipe()
        player = subprocess.Popen([tools / f"dxp{suffix}", "follower"], stdin=down[0], stdout=up[1])
        line = subprocess.Popen([tools / f"dxp_line{suffix}", "follower"], stdin=up[0], stdout=down[1])
        for end in (*down, *up):
            os.close(end)
        time.sleep(3)
        try:
            match(1, "-engine", "name=Waiting", *waiting, *engine("scan"),
                  "-each", "tc=1:00", "-variant", "international", "-maxmoves", 15)
        finally:
            for process in (player, line):
                process.kill()
                process.wait()


def matchreport():
    (package / "test.pdn").unlink(missing_ok=True) # to which a match adds its games
    match(4, *engine("scan", "name=One"), *engine("scan", "name=Other"), "-each", "tc=1+0.1",
          "-variant", "international-breakthrough", "-games", 4)
    report = subprocess.run([extension / f"matchreport{suffix}", package / "test.pdn"], check=True,
                            stdout=subprocess.PIPE, text=True).stdout
    print(report, flush=True)
    if report.count("addplayer") != 2 or report.count("addresult") != 4:
        sys.exit("the report does not have the match")


def dam():
    openings = ("-openings", f"file={extension}/openings/international/2-move.epd", "format=epd", "order=random")
    match(2, *engine("dam"), *engine("scan"), "-each", "tc=1:00", "-variant", "international",
          "-maxmoves", 8, "-games", 2, "-repeat", *openings)
    # Two at the same time, each with a port of its own
    match(2, *engine("dam", "name=One"), *engine("dam", "name=Other"), "-each", "tc=1:00",
          "-variant", "international", "-maxmoves", 8, "-games", 2, "-repeat", *openings)


print(run("-version"), run("-install"))
# Each of them, so that one run shows all that is wrong
failures = []
parts = [(install,), (hub,), (matchreport,), (damexchange,)]
if windows:
    parts += [(checkerboard,), *((old_engines, *pair) for pair in pairs), (dam,)]
for part, *arguments in parts:
    try:
        part(*arguments)
    except (SystemExit, Exception) as failure:
        failures.append(f"{part.__name__} {arguments}: {failure!r}")
        print("FAILED", failures[-1], flush=True)
sys.exit("\n".join(failures) or print("\nall is well"))
