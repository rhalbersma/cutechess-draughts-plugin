#!/usr/bin/env python3
"""
Plays short matches with the plug-in as people get it, over each protocol.

usage: package.py CUTECHESS TOOLS

CUTECHESS is the folder of cutechess-cli, with the plug-in in its folder plugins. The engines of the catalog are installed
there too. TOOLS has the examples dxp and dxp_line of ludi-dctl, and the engine ludi_checkers.dll of 32 bits for CheckerBoard.
"""

import hashlib
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import time
import urllib.request

package = pathlib.Path(sys.argv[1]).resolve()
plugin = package / "plugins" / "draughts"
tools = pathlib.Path(sys.argv[2]).resolve()
windows = os.name == "nt"
suffix = ".exe" if windows else ""
catalog = [entry for entry in json.loads((plugin / "engines" / "catalog.json").read_text())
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


def folder(name):
    return package / "engines" / name


def install(*names):
    for name in names:
        entry = next(e for e in catalog if e["id"] == name)
        there = folder(name)
        if there.exists():
            continue
        there.mkdir(parents=True)
        print("installing", name, "from", entry["url"], flush=True)
        request = urllib.request.Request(entry["url"], headers={"User-Agent": "Mozilla/5.0"})
        with urllib.request.urlopen(request, timeout=300) as answer:
            data = answer.read()
        if hashlib.sha256(data).hexdigest() != entry["sha256"]:
            sys.exit(f"{entry['url']} is another file than the catalog has")
        kind = entry["kind"]
        file = package / entry["url"].split("/")[-1] if kind != "file" else there / entry["engine"]["command"]
        file = file if kind != "archive" else package / "archive"
        file.write_bytes(data)
        if kind == "archive":
            if windows:
                # Not the tar that comes with Git, which may not know zip files
                unpack = [os.path.join(os.environ["SystemRoot"], "System32", "tar.exe"), "-xf", file, "-C", there]
            elif entry["url"].endswith(".zip"):
                unpack = ["unzip", "-q", file, "-d", there]
            else:
                unpack = ["tar", "-xf", file, "-C", there]
            subprocess.run(unpack, check=True)
        elif kind == "setup":
            subprocess.run([file, "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART", "/CURRENTUSER", f"/DIR={there}"],
                           check=True)
        elif kind == "dam":
            subprocess.run([plugin / "protocols" / "dam-v2.2_to_hub_bridge.exe", "-install", file, there], check=True)
        for needed, owner in entry.get("uses", {}).items():
            install(owner)
            shutil.copy(next(folder(owner).rglob(needed)), there)


def engine(name, *more):
    """What the catalog has of an engine, as arguments of cutechess-cli."""
    has = next(e for e in catalog if e["id"] == name)["engine"]
    there = folder(name)
    command = there / has["command"]
    return ["-engine", f"name={has['name']}", f"cmd={command}", f"proto={has['protocol']}",
            f"dir={there / has.get('workingDirectory', '.')}", *(f"arg={a}" for a in has.get("arguments", [])),
            *(f"option.{o['name']}={str(o['value']).lower()}" for o in has.get("options", [])), *more]


def hub():
    install("scan", "anadam", *(["tavola", "kingsrow-international"] if windows else []))
    others = [*engine("tavola"), *engine("kingsrow-international")] if windows else []
    match(12 if windows else 2, *engine("scan"), *engine("anadam"), *others,
          "-each", "tc=3+0.1", "-variant", "international", "-maxmoves", 30, "-games", 2, "-repeat",
          "-openings", f"file={plugin}/openings/international/3-move.epd", "format=epd", "order=random")
    if windows:
        install("run-fryske")
        match(2, *engine("run-fryske"), *engine("scan"), "-each", "tc=3+0.1",
              "-variant", "frisian", "-maxmoves", 30, "-games", 2)


def checkerboard():
    names = ["cake", "kingsrow", "guinn", "darkhorse"]
    install(*names)
    engines = [word for name in names for word in engine(name)]
    match(12, *engines, "-each", "tc=3+0.1", "option.hashsize=64", "-variant", "checkers", "-maxmoves", 30,
          "-games", 2, "-repeat", "-openings", f"file={plugin}/openings/checkers/3-move.epd", "format=epd", "order=random")

    # An engine that doesn't start says why.
    alone = package / "alone"
    alone.mkdir(exist_ok=True)
    shutil.copy(next(folder("darkhorse").glob("DarkHorse*.dll")), alone / "alone.dll")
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


def damexchange():
    # One program that waits for a game: the engine, and its line to the network.
    down, up = os.pipe(), os.pipe()
    waiting = subprocess.Popen([tools / f"dxp{suffix}", "follow"], stdin=down[0], stdout=up[1])
    line = subprocess.Popen([tools / f"dxp_line{suffix}", "follow"], stdin=up[0], stdout=down[1])
    for end in (*down, *up):
        os.close(end)
    time.sleep(3)
    try:
        match(1, "-engine", "name=Waiting", "proto=dxp", "cmd=localhost:27531", *engine("scan"),
              "-each", "tc=1:00", "-variant", "international", "-maxmoves", 15)
    finally:
        for process in (waiting, line):
            process.kill()


def dam():
    install("dam")
    openings = ("-openings", f"file={plugin}/openings/international/2-move.epd", "format=epd", "order=random")
    match(2, *engine("dam"), *engine("scan"), "-each", "tc=1:00", "-variant", "international",
          "-maxmoves", 8, "-games", 2, "-repeat", *openings)
    # Two at the same time, each with a port of its own
    match(2, *engine("dam", "name=One"), *engine("dam", "name=Other"), "-each", "tc=1:00",
          "-variant", "international", "-maxmoves", 8, "-games", 2, "-repeat", *openings)


print(run("-version"))
# Each of them, so that one run shows all that is wrong
failures = []
for part in (hub, *((checkerboard, dam) if windows else ()), damexchange):
    try:
        part()
    except (SystemExit, Exception) as failure:
        failures.append(f"{part.__name__}: {failure!r}")
        print("FAILED", failures[-1], flush=True)
sys.exit("\n".join(failures) or print("\nall is well"))
