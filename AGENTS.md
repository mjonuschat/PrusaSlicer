# AGENTS.md

BOSS rules for coding agents. BOSS (Best of SuperSlicer) is a fork of
[PrusaSlicer](https://github.com/prusa3d/PrusaSlicer). It fixes bugs and ports features from
OrcaSlicer, SuperSlicer and preFlight.

Read `CLAUDE.md` and the matching files in `.claude/rules/` first. They are upstream's rules and
they apply, except where this file says otherwise. Direct user instructions come before both.

## Where BOSS differs from `CLAUDE.md`

| Topic | BOSS rule |
|---|---|
| History | Use `jj` (Jujutsu), colocated with git. |
| Commit messages | Use Conventional Commits, not `PD-<ticket>:`. |
| Builds | Use `build.cmake` for full builds. The Debug recipe in `CLAUDE.md` stays valid for one library and its tests. |

## Branches

- `boss` is the 3.x trunk. It is only the base. A complete build is composed from `boss` and the
  `feature-*` and `bugfix-*` bookmarks.
- Each feature or bugfix is a `feature-*` or `bugfix-*` bookmark that forks from `boss`.
- `boss-legacy` holds BOSS 2.9.x. It does not descend from `boss`. Never rebase, move or push it.
- `master` tracks upstream. The `upstream` remote is PrusaSlicer and `origin` is the fork.
- `release-notes` and `upstream-tracking` are orphan branches. Edit them in a temporary
  `jj workspace`. A checkout in the main workspace can commit ignored files to them.

## Version control

- Use `jj squash`, `jj absorb` and `jj rebase` to edit history. Do not use `git rebase`,
  `git commit --fixup` or autosquash.
- A detached `HEAD` in git is normal here.
- Run `jj git fetch` before `jj git push`. Run `jj git push --dry-run` first when you rewrite
  history.
- Push only `boss`, `feature-*` and `bugfix-*` bookmarks in normal work.
- If you rewrite a commit in `boss`, rebase every bookmark that descends from it.
- Do not commit or merge composed `build/*` commits into `boss`.
- To sync with upstream, publish a nightly or cut a release, use the `boss-release` skill in
  `.agents/skills/boss-release/`.

## Build and test

```bash
cmake -P build.cmake                        # Dependencies and slicer
cmake -P build.cmake -- --target deps       # Dependencies only (slow, one time)
cmake -P build.cmake -- --target slicer     # Slicer only
cmake -P build.cmake -- --target install    # Slicer and the macOS .app
cd build && ctest                           # All tests
```

Add `--arch x86_64` to cross-compile on macOS. Only the `install` target assembles the `.app`.

## Settings

BOSS features register settings and behavior through their own feature modules. Inspect the
owning module and the existing settings before you add one.

## Writing

These rules cover commit messages, code comments, documentation, and issue and PR text.

- Say what the thing does or what changed, and why.
- Use plain, literal words and active voice. Name the actor.
- Cut what the reader does not need: filler, stacked hedges, marketing words, repeated summaries.
- In user-facing text, describe behavior, not implementation.
- Leave out internal ticket ids and the history of your edits.
- Use straight quotes. Do not use em or en dashes.

## Code comments

Delete a comment unless it gives a reason the code cannot show, states a constraint, or points
to something outside the code. Keep the Doxygen `@brief` that `CLAUDE.md` requires on public
headers. Update or delete comments that your change makes wrong.

## Code

- Match the surrounding code and reuse existing helpers.
- Do not add checks or fallbacks for cases that cannot happen.
- Remove code that your change makes unused.
- Define a repeated value once.

## Commit messages

[Conventional Commits](https://www.conventionalcommits.org/): `<type>(<scope>): <description>`

- Types: `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`,
  `revert`.
- Use the imperative mood and sentence case, with no final period, in at most 72 characters.
- Wrap the body at 100 characters. Explain what changed and why.
- Mark a breaking change with a `BREAKING CHANGE:` footer, not with `!`.

## Before you commit

Review the diff against the rules above and fix every confirmed issue. Use the crosscheck
`deslop` and `comments` lenses if you have them.

Amend a fix into its commit while that commit is unpushed. After a push, add a new commit.

## Release notes

`CHANGELOG.md` lives on the `release-notes` branch. Do not add it to `boss`, a feature branch or
`build/*`.

For each code change, add the user-visible update or fix under `## Unreleased`, as a separate
commit on `release-notes`. If a change has no release-note impact, say so when you summarize the
commit. Read `doc/boss/Changelog.md` before you write the entry.

## Porting

Before you port code from another slicer, read `doc/boss/Porting.md`.
