# Porting from other slicers

## Attribution

When porting code from other projects, add a copyright line at the bottom of the existing copyright block (before the `///|/` separator that precedes the license statement):

```
///|/ Copyright (c) <project> <year> <author name> @<github handle>
```

**Year format:**
- Use the year of the earliest relevant commit from the source project's git log (not the year of porting).
- If the author's contributions span multiple years, use a range: `2024 - 2026`.
- When later commits extend an existing attribution to a new year, update the range (e.g., `2024` → `2024 - 2026`).
- Do not use trailing `+` (e.g., `2024+`). Use explicit ranges instead.

**Author name:** Prefer the actual author name extracted from the source project's git log over the organization name. When no real name is available, use the GitHub handle only (e.g., `SoftFever @SoftFever`).

Known author name mappings:
- `@supermerill` → `Remi Durand` (found in existing PrusaSlicer copyright headers)
- `@oozebot` (preFlight) → use `oozeBot R&D @oozebot` (organization, not individual)

**Scope:** Only add the line to files that contain ported code, and only once per author per file. Mention the source project and version in the commit message (e.g., "Ported from preFlight v0.9.9.").

## Origin Tracking

Every ported feature must be tracked with its source slicer and the version/commit it was ported from. Use it to find later upstream improvements and fixes for ported features. The tracking data lives in `ORIGINS.md` on the orphan `upstream-tracking` git branch (parallel to how `release-notes`/`CHANGELOG.md` works; do not merge it into `boss`, `boss-legacy`, or `build/*`), not in the source tree and not in agent memory.

For each ported feature, record:
- **Source slicer** (OrcaSlicer, SuperSlicer, preFlight, etc.)
- **Source version or commit** at the time of porting
- **BOSS commit hash** where the feature was added

When a source slicer releases a new version, compare against our tracked "ported from" version to identify relevant updates.

A rebase onto a new PrusaSlicer tag is not a port. It needs no `ORIGINS.md` entry and no `CHANGELOG.md` entry, unless it changes behavior a user sees.
