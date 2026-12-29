#!/usr/bin/env python3
"""Print read-only BOSS release context for the current repository."""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path


RELEASE_RELEVANT_PREFIXES = (
    ".flatpak/",
    ".github/",
    "bundled_deps/",
    "cmake/",
    "deps/",
    "resources/",
    "src/",
    "tests/",
)
RELEASE_RELEVANT_FILES = {
    "build.cmake",
    "CMakeLists.txt",
    "CMakePresets.json",
    "version.inc",
}


def git(repo: Path, *args: str, check: bool = True) -> str:
    result = subprocess.run(
        ["git", "-C", str(repo), *args],
        check=False,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    if check and result.returncode != 0:
        raise RuntimeError(result.stderr.strip() or "git command failed")
    return result.stdout.strip()


def git_ok(repo: Path, *args: str) -> bool:
    result = subprocess.run(
        ["git", "-C", str(repo), *args],
        check=False,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
        text=True,
    )
    return result.returncode == 0


def repo_root(path: Path) -> Path:
    root = git(path, "rev-parse", "--show-toplevel")
    return Path(root)


def read_version_inc(repo: Path) -> dict[str, str]:
    version_inc = repo / "version.inc"
    values: dict[str, str] = {}
    if not version_inc.exists():
        return values

    pattern = re.compile(r'^\s*set\((SLIC3R_[A-Z0-9_]+)\s+"([^"]*)"\)')
    for line in version_inc.read_text(encoding="utf-8").splitlines():
        match = pattern.match(line)
        if match:
            values[match.group(1)] = match.group(2)
    return values


def first_line(value: str) -> str:
    return value.splitlines()[0] if value else ""


def short_rev(repo: Path, ref: str) -> str:
    if not git_ok(repo, "rev-parse", "--verify", "--quiet", ref):
        return "(missing)"
    return git(repo, "rev-parse", "--short=10", ref)


def bool_text(value: bool | None) -> str:
    if value is None:
        return "unknown"
    return "yes" if value else "no"


def ref_equal(repo: Path, left: str, right: str) -> bool | None:
    if not git_ok(repo, "rev-parse", "--verify", "--quiet", left):
        return None
    if not git_ok(repo, "rev-parse", "--verify", "--quiet", right):
        return None
    return git(repo, "rev-parse", left) == git(repo, "rev-parse", right)


def is_ancestor(repo: Path, ancestor: str, descendant: str) -> bool | None:
    if not ancestor:
        return None
    if not git_ok(repo, "rev-parse", "--verify", "--quiet", ancestor):
        return None
    if not git_ok(repo, "rev-parse", "--verify", "--quiet", descendant):
        return None
    return git_ok(repo, "merge-base", "--is-ancestor", ancestor, descendant)


def status_paths(repo: Path) -> list[str]:
    result = subprocess.run(
        ["git", "-C", str(repo), "status", "--porcelain=v1", "-z", "--untracked-files=all"],
        check=True, stdout=subprocess.PIPE,
    )
    entries = iter(result.stdout.decode("utf-8", errors="surrogateescape").split("\0"))
    paths: list[str] = []
    for entry in entries:
        if not entry:
            continue
        paths.append(entry[3:])
        if "R" in entry[:2] or "C" in entry[:2]:
            paths.append(next(entries))
    return paths


def is_release_relevant_path(path: str) -> bool:
    return (
        path in RELEASE_RELEVANT_FILES
        or path.endswith("/CMakeLists.txt")
        or path.startswith(RELEASE_RELEVANT_PREFIXES)
    )


def release_notes_status(repo: Path) -> tuple[str, str]:
    if not git_ok(repo, "show-ref", "--verify", "--quiet", "refs/heads/release-notes"):
        return "missing", "local release-notes branch not found"

    commit = git(repo, "rev-parse", "release-notes")
    orphan = "no" if git_ok(repo, "merge-base", "release-notes", "boss") else "yes"
    changelog = "yes" if git_ok(repo, "cat-file", "-e", "release-notes:CHANGELOG.md") else "no"
    unreleased = "unknown"
    if changelog == "yes":
        body = git(repo, "show", "release-notes:CHANGELOG.md")
        unreleased = "yes" if "\n## Unreleased" in f"\n{body}" else "no"
    return "present", f"{commit[:10]}, orphan={orphan}, changelog={changelog}, unreleased={unreleased}"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("repo", nargs="?", default=".", help="repository path")
    args = parser.parse_args()

    try:
        repo = repo_root(Path(args.repo).resolve())
        values = read_version_inc(repo)
        branch = first_line(git(repo, "branch", "--show-current", check=False)) or "(detached)"
        status = git(repo, "status", "--short")
        closest_tag = git(
            repo, "describe", "--tags", "--match", "version_*", "--exclude", "*+boss",
            "--abbrev=0", "boss", check=False,
        )
        tags = git(repo, "tag", "--list", "version_*", "--sort=-v:refname", check=False)
        upstream_tags = [tag for tag in tags.splitlines() if not tag.endswith("+boss")]
        latest_tag = upstream_tags[0] if upstream_tags else ""
        version = re.match(r"^(version_\d+\.\d+\.\d+)(?:-|$)", latest_tag)
        if version and version.group(1) in upstream_tags:
            latest_tag = version.group(1)
        latest_tag_on_boss = is_ancestor(repo, latest_tag, "boss")
        boss_equals_origin = ref_equal(repo, "boss", "origin/boss")
        legacy_equals_origin = ref_equal(repo, "boss-legacy", "origin/boss-legacy")
        rebase_needed = None if latest_tag_on_boss is None else not latest_tag_on_boss
        release_dirty_paths = [path for path in status_paths(repo) if is_release_relevant_path(path)]
        head_changelog = "yes" if git_ok(repo, "cat-file", "-e", "HEAD:CHANGELOG.md") else "no"
        notes_state, notes_detail = release_notes_status(repo)

        print(f"repo: {repo}")
        print(f"branch: {branch}")
        print(f"head: {short_rev(repo, 'HEAD')}")
        print(f"boss: {short_rev(repo, 'boss')}")
        print(f"origin_boss: {short_rev(repo, 'origin/boss')}")
        print(f"boss_equals_origin_boss: {bool_text(boss_equals_origin)}")
        print(f"boss_legacy: {short_rev(repo, 'boss-legacy')}")
        print(f"boss_legacy_equals_origin_boss_legacy: {bool_text(legacy_equals_origin)}")
        print(f"worktree_dirty: {'yes' if status else 'no'}")
        print(f"release_relevant_dirty: {bool_text(bool(release_dirty_paths))}")
        print(f"slic3r_version: {values.get('SLIC3R_VERSION', '(missing)')}")
        print(f"slic3r_build_id: {values.get('SLIC3R_BUILD_ID', '(missing)')}")
        print(f"closest_version_tag: {closest_tag or '(none)'}")
        print(f"latest_version_tag: {latest_tag or '(none)'}")
        print(f"latest_version_tag_on_boss: {bool_text(latest_tag_on_boss)}")
        print(f"upstream_rebase_needed: {bool_text(rebase_needed)}")
        print(f"build_bookmark_name: build/{values.get('SLIC3R_VERSION', '(missing)')}")
        print(f"head_contains_changelog: {head_changelog}")
        print(f"release_notes_branch: {notes_state} ({notes_detail})")
        if release_dirty_paths:
            print("release_relevant_dirty_paths:")
            for path in release_dirty_paths:
                print(f"  {path}")
        if status:
            print("dirty_paths:")
            for line in status.splitlines():
                print(f"  {line}")
        return 0
    except Exception as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
