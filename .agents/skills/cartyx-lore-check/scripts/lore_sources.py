#!/usr/bin/env python3
"""Locate the lore snapshot and relevant Markdown before a Cartyx story review."""
import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys

REPO = "https://github.com/biozal/cartyx-lore.git"
GAME = Path(__file__).resolve().parents[4]
EMPIRE = "regions/north-east/factions/echor-empire.md"
HOUSE = "dm/regions/north-east/factions/echor-empire"
CITY = "dm/regions/south/cities"
MAP = "regions/region-map.md"
BASE = ["AGENT.md", "dm/canon-errata.md", "dm/campaign-state.md"]
SOURCES = {
    "world": ["lore.md", MAP, "regions.md", "races.md", "gods.md"],
    "npc": ["npc-guidelines.md", "settlements.md", "franchise-glossary.md", "races.md"],
    "boston": [EMPIRE, f"{HOUSE}/house-adams.md", MAP],
    "border": [MAP, EMPIRE, f"{HOUSE}/house-brown.md", f"{HOUSE}/house-smith.md",
               f"{CITY}/corridor-states.md", f"{CITY}/louisville.md"],
    "south": [MAP, "dm/regions/south/states/tennessee.md", f"{CITY}/nashville.md",
              f"{CITY}/chattanooga.md", f"{CITY}/atlanta.md"],
    "valecross": [EMPIRE, "kanka-export/markdown/families/234393-234393.md"],
    "academy": [f"{CITY}/cumming.md", "dm/regions/south/factions/arcanum-conclave.md"],
}


def git(*args, cwd=None):
    try:
        return subprocess.run(
            ["git", "--no-optional-locks", *args], cwd=cwd, text=True, timeout=15,
            env=dict(os.environ, GIT_TERMINAL_PROMPT="0"), capture_output=True,
            check=True,
        ).stdout.strip()
    except (OSError, subprocess.SubprocessError):
        return None


def locate(explicit):
    if explicit:
        return Path(explicit).expanduser().resolve()
    choices = [Path.cwd().parent / "cartyx-lore", GAME.parent / "cartyx-lore",
               Path.home() / "Developer" / "cartyx-lore"]
    return next((p.resolve() for p in choices if (p / "AGENT.md").is_file()), None)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("topics", nargs="+", choices=[*SOURCES, "all"])
    parser.add_argument("--lore", default=os.getenv("CARTYX_LORE_DIR"), help="lore checkout")
    parser.add_argument("--offline", action="store_true", help="skip GitHub revision check")
    parser.add_argument("--extra", action="append", default=[], help="another relative .md path")
    parser.add_argument("--find", action="append", default=[], help="literal text to locate in selected files")
    args = parser.parse_args()
    root = locate(args.lore)
    upstream = None
    if args.offline:
        print("GitHub HEAD unchecked (offline).")
    else:
        result = git("ls-remote", REPO, "HEAD")
        if result is None:
            print("GitHub HEAD unavailable. Check access or use a labeled local snapshot.")
        elif not result:
            print("GitHub advertises no HEAD. Only local evidence can be checked here.")
        else:
            upstream = result.split()[0]
            print("GitHub HEAD", upstream)
    if root is None or not root.is_dir():
        parser.error("No lore checkout. Set CARTYX_LORE_DIR or use the GitHub source directly.")
    print("Reading", root)
    toplevel = git("rev-parse", "--show-toplevel", cwd=root)
    head = git("rev-parse", "HEAD", cwd=root) if toplevel and Path(toplevel).resolve() == root else None
    if head:
        print("Local HEAD", head, git("branch", "--show-current", cwd=root) or "(detached)")
    else:
        print("Local revision unknown. Verify source provenance manually.")
    if upstream and head != upstream:
        print("REVISION MISMATCH. Read the upstream files too before relying on local changes.")
    topics = list(SOURCES) if "all" in args.topics else args.topics
    files = list(dict.fromkeys(BASE + [f for t in topics for f in SOURCES[t]] + args.extra))
    issues = 0
    hits = {term: [] for term in args.find}
    for name in files:
        path = (root / name).resolve()
        if (not path.is_relative_to(root) or path.suffix != ".md"
                or Path(name).is_absolute() or ".." in Path(name).parts):
            parser.error("Expected a relative Markdown path inside the lore checkout.")
        try:
            data = path.read_bytes()
            body = data.decode("utf-8-sig")
            if not body.strip():
                raise ValueError("empty source")
        except (OSError, UnicodeError, ValueError) as exc:
            print("UNUSABLE", name, exc)
            issues += 1
            continue
        status = git("--literal-pathspecs", "status", "--porcelain", "-uall", "--ignored",
                     "--", name, cwd=root) if head else None
        state = "unknown" if status is None else ("working" if status else "clean")
        print(f"{state:8} {hashlib.sha256(data).hexdigest()[:12]}  {name}")
        for term in hits:
            numbers = [str(i) for i, line in enumerate(body.splitlines(), 1)
                       if term.casefold() in line.casefold()]
            if numbers:
                hits[term].append(f"{name}:{','.join(numbers)}")
    for term, matches in hits.items():
        print(repr(term), *matches or ["no hits in these files"], sep="\n  ")
    print("Read the cited sections and check meaning, date and audience. This inventories sources only.")
    return 1 if issues else 0


if __name__ == "__main__":
    sys.exit(main())
