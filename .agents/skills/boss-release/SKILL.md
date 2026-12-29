---
name: boss-release
description: Use when importing a new upstream PrusaSlicer version_* tag into BOSS 3.0 (rebasing boss and the feature/bugfix bookmarks), publishing nightlies, or cutting a BOSS release as a build/<version> bookmark and tag.
---

# BOSS Release

## Overview

Use this skill for the manual BOSS release train.

BOSS 3.0 uses this layout:

- `boss` is the trunk. It holds the BOSS build system and registries on top of an upstream tag.
- Each feature or bugfix is a `feature-*` or `bugfix-*` bookmark that forks from `boss`.
- `cmake/boss/release/publish.py` composes the bookmarks onto `boss` as `build/<version>` and pushes it. The nightly is `build/nightly`.
- `boss-legacy` is the 2.9.x branch. It does not descend from the trunk. Never rebase, move, or push it.

## Ground Rules

- Do not invent new release branches, preview releases, tags, or CI behavior.
- Ask before any `git push`, tag creation, GitHub release mutation, or destructive command.
- Never touch `boss-legacy`. Check that `boss-legacy` and `origin/boss-legacy` still match before and after any history work.
- Keep `CHANGELOG.md` on the orphan `release-notes` branch. Do not merge it into `boss`, a feature branch, or `build/*`.
- Prefer local repository evidence first. Use GitHub releases only when tags are missing or ambiguous.
- Resolve small mechanical rebase conflicts autonomously when the correct result is clear. Stop for semantic conflicts, broad refactors, unclear deleted/renamed code, or conflicts that affect release behavior.
- Dirty local paths do not block read-only checks or fetches. If release-relevant paths are dirty or the fork/upstream remote mapping is unclear, stop and clarify before rebasing, branching, or committing.
- Use `jj` for history work. Do not use `git rebase`.

## Trigger Routing

- "update boss", "update for the new upstream release", or "import alpha/beta N" means Workflow A.
- Treat `foundation` as another name for `boss`.
- "release boss" means Workflow B.
- "publish a nightly" means steps 13 and 14 of Workflow A. It needs no new upstream tag.
- Ambiguous "release" requests require one clarification: ask whether to prepare `boss` for upstream/nightlies or cut a release.

## Initial Checks

Run these before either workflow:

```bash
python3 .agents/skills/boss-release/scripts/release_info.py
git status --short
git remote -v
jj bookmark list boss boss-legacy
```

Identify the fork remote, the upstream PrusaSlicer remote, the current `SLIC3R_VERSION`, the closest and the latest `version_*` tag, and whether `boss` already contains the latest tag. Note the `boss-legacy` commit id.

## Workflow A: Update `boss` to a new upstream tag

Use for a new upstream `version_*` tag.

1. Run `jj git fetch --all-remotes`. Run `release_info.py` again.
2. If `upstream_rebase_needed=no` and `release_relevant_dirty=no`, stop. Tell the user that no update is needed.
3. Find the root of `boss`: the first commit above the old upstream tag. It is the `ci(workflows)` commit. Rebase from that root onto the new tag:

   ```bash
   jj rebase -s <boss-root> -d version_<new>@upstream
   ```

   This moves `boss` and every feature and bugfix bookmark that descends from it. `boss-legacy` does not move. Confirm that.
4. Delete orphaned composed commits with `python3 cmake/boss/release/publish.py --cleanup`. Do this after you delete a local `build/*` bookmark. `publish.py` regenerates the chains. Also look for conflicted commits that no bookmark points at (stray drafts). Ask the user before you abandon them.
5. Resolve conflicts one commit at a time, oldest first:

   ```bash
   jj new <conflicted-commit>
   # edit the files
   jj squash --into <conflicted-commit> --use-destination-message
   ```

   Rebasing and squashing a stack of about 200 commits can take minutes. Use long timeouts.
6. Apply these conflict rules:
   - `ci(workflows)` deletes upstream's `.github/workflows/*` on purpose. Resolve a conflict on an upstream workflow file as deleted. Keep the BOSS workflows.
   - A commit upstream already includes (for example a build fix in `GlobalDependencies.cmake`) is a duplicate. Abandon our copy.
   - Fix a conflict in the commit that owns the change. Do not add a trailing fix commit to unpushed work.
7. Check the upstream diff for removed or renamed symbols that BOSS code uses. A branch that uses such a symbol can look fine alone and still fail once composed.
8. Compose and build the full stack. Use a throwaway jj workspace:

   ```bash
   jj workspace add .worktrees/compose-check
   cd .worktrees/compose-check
   python3 cmake/boss/release/compose.py --manifest cmake/boss/release/manifest.json \
       --base boss --version <name> --repo .
   ```

   Then check out the composed bookmark in the main workspace. Build with `cmake -P build.cmake -- --target slicer`. Rebuild deps first with `--target deps` when the dependency versions changed. Run `ctest` in `build/`. Afterward, move the main workspace off the composed commit (`jj new boss`) and run `jj workspace forget` for the throwaway workspace. Then delete the `build/<name>` bookmark and run `publish.py --cleanup`. The cleanup keeps any commit that a workspace still uses.
9. Fix a failure on the branch that owns it.
   - Unpushed commit: amend or squash the fix into it.
   - Pushed commit: add a new commit.
10. Check dependency changes. Compare the upstream diff of `deps/`, `cmake/modules/GlobalDependencies.cmake`, and `CMakeLists.txt` files with `.flatpak/io.github.mjonuschat.PrusaSlicer.yml`.
    - Flathub (`flathub/com.prusa3d.PrusaSlicer`) publishes a prerelease on `beta` and a stable release on `master`. The branch lags until Prusa publishes. Compare with the previous tag's manifest, and say that you did.
    - These differences are intentional: Sentry is excluded, no `mold` linker, binaries are stripped, the app id is `io.github.mjonuschat.PrusaSlicer`, and GLU uses another mirror.
    - `hidapi` is a bundled dependency on Windows only. Linux finds it through pkg-config. It needs no Flatpak source entry.
11. Summarize: upstream tag, rebase result, conflicts and how you resolved them, dependency findings, build and test results. Ask before you push.
12. Push with a dry run first. Push only `boss` and the feature and bugfix bookmarks. Never push `boss-legacy` or `release-notes`:

    ```bash
    jj git fetch
    jj git push --dry-run --remote origin -b 'glob:feature-*' -b 'glob:bugfix-*' -b boss
    ```

13. Ask before the nightly. Then run `python3 cmake/boss/release/publish.py`. It pushes `build/nightly`. CI builds it, publishes the nightly release, and deletes the `build/*` branch.
14. Watch the `Build` run on `build/nightly` until it ends. Report the result per platform.

A rebase onto a new upstream tag needs no `CHANGELOG.md` entry and no `ORIGINS.md` entry. Add an entry only for a user-visible change or a new port.

## Local Build Notes

- With CMake 4.5, configuring on macOS can fail with `install TARGETS given no BUNDLE DESTINATION` for `slic3r-app-launcher`. `-DCMAKE_MACOSX_BUNDLE=OFF` works locally. CI pins CMake 3.31 and does not need it.
- `jj` commands that print templates need `++"\n"`. A bare `\n` is a syntax error.

## Workflow B: Cut New Release

Use for requests like "release boss", "let's cut a boss release", or "release current boss".

For 3.0 the release content is `boss` plus the feature and bugfix bookmarks in `cmake/boss/release/manifest.json`. Compose and verify that content before the release. Ask the user which revision to use as the release source. Confirm the source includes the verified composition. If it does not, stop and ask how to include the missing content. Do not cut a 3.0 release from `boss-legacy`.

1. Confirm the source branch is at the intended commit and determine the closest upstream `version_*` tag.
2. Read `SLIC3R_VERSION` from `version.inc`; this is the release version.
3. Create a new commit on top of the source revision that the user named. Do not create a `release/*` bookmark. A 3.x release is the `build/<SLIC3R_VERSION>` bookmark and the tag that CI creates.
4. Update only BOSS identity fields in `version.inc`, replacing remaining `UNKNOWN` build identity with `BOSS`. Do not rewrite upstream version numbers unless they are clearly stale.
5. Commit exactly:

```text
chore(release): Release PrusaSlicer+BOSS <SLIC3R_VERSION>
```

6. Prepare `CHANGELOG.md` on `release-notes` as described below. Keep the shipped entries under `## Unreleased` for CI.
7. Create `build/<SLIC3R_VERSION>` at the release commit. This preserves the user-selected source and release identity. Do not use `publish.py` with its default base if it would omit that commit.
8. Show the build bookmark, version, release commit, release diff, release-notes commit, and dirty status. Explain that CI will create a GitHub release and tag and push a release-notes update. Ask before pushing or allowing those mutations.
9. After approval, fetch and dry-run the pushes. Push `release-notes` first, then push `build/<SLIC3R_VERSION>`.
10. After the push, delete the local `build/<SLIC3R_VERSION>` bookmark. The tag `version_<SLIC3R_VERSION>+boss` keeps the release commit.
11. Watch the Build run through completion. Verify each platform, the GitHub prerelease or release, its assets, the tag, the release-notes update, and the Pages version-information job. CI deletes the remote `build/*` branch after publication. Report any failure separately from the release state.

## Release Notes and CI

Check the current reusable release workflow and changelog extraction script before publishing. The workflow lives in `mjonuschat/prusaslicer-ci`, not this repository. The current 3.0 workflow uses the `build/<version>` branch name as the release version. It creates the tag `version_<version>+boss`; do not add `+boss` to the branch version.

CI requires a nonempty `## Unreleased` section. It extracts that section for the release, moves it into a dated version section, and commits and pushes `release-notes`. If the section is already empty, extraction fails before the release is created. Do not finalize it locally while CI uses this workflow.

Before publishing:

- Inspect `CHANGELOG.md` on `release-notes`. Confirm `## Unreleased` contains the shipped entries and no dated section already exists for the version.
- Include only user-visible changes, fixes, porting notes, and release-critical caveats. Do not add a generic upstream-base note.
- Confirm the remote `release-notes` branch contains these entries before pushing `build/<version>`. Ask before pushing it.
- Confirm the `github-pages` environment permits the release build branch. If the Pages job fails, check whether release creation already succeeded before any retry.

After CI succeeds, fetch `origin`. Verify that CI moved the shipped entries into the dated section and left `## Unreleased` empty. Confirm that the remote build branch was deleted and the tag points to the released commit.

## Version Checks

- `build/<version>` must use the literal `SLIC3R_VERSION` value.
- The release commit message must use the same version value.
- If `version.inc`, the closest upstream tag, and the requested branch name disagree, stop and ask.
