#          Copyright Rein Halbersma 2027.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          http://www.boost.org/LICENSE_1_0.txt)

"""MkDocs hooks that let the Markdown read the same on GitHub and in the manual.

The manual is the files under docs_dir. A relative link to any other file is pointed at that file on GitHub.

A command is written once, for the Command Prompt of Windows, in a fence with the language bat. The manual shows it in
three tabs: as written, for PowerShell and for bash.
"""

import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
GITHUB = "https://github.com/rhalbersma/cutechess-draughts-extension/"
LINK = re.compile(r"\]\((?![a-z]+:)([^)#\s]+)(#[^)\s]*)?\)")
COMMAND = re.compile(r"^```bat\n(.*?)^```$", re.M | re.S)
# The programs in the folder where a command is given, and below it. Only the Command Prompt looks there without being told.
HERE = re.compile(r"(^|\| )(cutechess-cli|bayeselo|extensions)\b", re.M)


def powershell(command):
    return HERE.sub(r"\1.\\\2", re.sub(r"\^$", "`", command, flags=re.M))


def bash(command):
    return HERE.sub(r"\1./\2", re.sub(r"\^$", r"\\", command.replace("\\", "/"), flags=re.M))


def tabs(fence):
    shown = []
    for name, language, text in (
        ("Command Prompt", "bat", fence.group(1)),
        ("PowerShell", "powershell", powershell(fence.group(1))),
        ("bash", "bash", bash(fence.group(1))),
    ):
        block = f"```{language}\n{text}```".replace("\n", "\n    ")
        # The mark has the first tab begin a set of its own, also right after another command
        shown.append(f'==={"" if shown else "!"} "{name}"\n\n    {block}\n')
    return "\n".join(shown)


def on_page_markdown(markdown, page, config, files):
    docs = pathlib.Path(config["docs_dir"]).resolve()
    here = (docs / page.file.src_uri).parent

    # A link to a page, or to no file at all, is left as written, for MkDocs to resolve or report.
    def relink(link):
        target = (here / link.group(1)).resolve()
        if target.is_relative_to(docs) or not target.exists():
            return link.group(0)
        kind = "tree" if target.is_dir() else "blob"
        return f"]({GITHUB}{kind}/main/{target.relative_to(ROOT).as_posix()}{link.group(2) or ''})"

    return COMMAND.sub(tabs, LINK.sub(relink, markdown))
