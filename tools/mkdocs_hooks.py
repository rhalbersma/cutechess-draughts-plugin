#          Copyright Rein Halbersma 2027.
# Distributed under the Boost Software License, Version 1.0.
#    (See accompanying file LICENSE_1_0.txt or copy at
#          http://www.boost.org/LICENSE_1_0.txt)

"""MkDocs hooks that let the Markdown read the same on GitHub and in the manual.

The manual has README.md as its index and the files under docs_dir as its other pages. A relative link is written for
GitHub, against the file it sits in, so each one is pointed at the page of the manual for that file, or at the file on
GitHub where the manual has none.

A command is written once, for the Command Prompt of Windows, in a fence with the language bat. The manual shows it in
three tabs: as written, for PowerShell and for bash.
"""

import pathlib
import posixpath
import re

from mkdocs.structure.files import File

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


def on_files(files, config):
    files.append(File.generated(config, "index.md", abs_src_path=str(ROOT / "README.md")))
    return files


def on_page_markdown(markdown, page, config, files):
    docs = pathlib.Path(config["docs_dir"]).resolve().relative_to(ROOT).as_posix()

    def in_repository(uri):
        return "README.md" if uri == "index.md" else f"{docs}/{uri}"

    served = {in_repository(f.src_uri): f.src_uri for f in files.documentation_pages()}
    here = posixpath.dirname(in_repository(page.file.src_uri))

    # A link to no file at all is left as written, for --strict to report.
    def relink(link):
        target = posixpath.normpath(posixpath.join(here, link.group(1)))
        if target in served:
            target = posixpath.relpath(served[target], posixpath.dirname(page.file.src_uri) or ".")
        elif (ROOT / target).exists():
            target = f"{GITHUB}{'tree' if (ROOT / target).is_dir() else 'blob'}/main/{target}"
        else:
            return link.group(0)
        return f"]({target}{link.group(2) or ''})"

    return COMMAND.sub(tabs, LINK.sub(relink, markdown))
