# Changelog

Manual changelog for BOSS-specific updates, fixes, and porting notes.

This file is intentionally maintained by hand so release-relevant context is not
lost during the rebase and squash based workflow.

## Unreleased

### Added

- Paint-on Line Drawing: Ctrl+click sets the start of a line and the next click
  paints it, in every painting tool with the sphere or circle brush. Makes straight
  seams and support borders easy, and snaps to vertical when close. Ported from
  preFlight.
- Bed Number Placeholder: `{bed_number}` now works in custom G-code, not only in
  output filenames.
- First Layer Fan Speed: sets an exact part fan speed for the first layer, and the
  fan ramp then starts from that speed. Gives a conduction-cooled hotend some
  airflow on the first layer without hurting bed adhesion. Has no effect while
  "Disable fan for the first" is above 0. Ported from OrcaSlicer.
- Center: moves the selected objects to the center of their bed. Several objects move as
  a group and keep their layout and height.
- Lock Objects: a locked object keeps its place. It cannot be moved, rotated, scaled or cut,
  and arrange places the other objects around it.
- Lock Beds: keeps a finished bed as it is. Its objects and wipe tower stay in place, and
  arrange, import and paste put nothing on it.

### Changed

### Fixed

- Bed Names: custom G-code that uses `{bed_name}` kept the old name after a bed
  was renamed, until another change caused a new slice.
- Bed Names: undo now brings back a deleted bed under its own name instead of the default
  one, and a rename can be undone as a step of its own.
- Wipe Tower: fixes slicing with a wipe tower on printers with more than 5 tools, such as
  the CORE One INDX 8T. Slicing could hang, crash, or export G-code with wipe tower moves
  far outside the bed without a warning.
- Exclude Object for Skirt/Brim: fixes the skirt showing as a solid shape over the whole
  plate, which hid the objects in Mainsail, Fluidd and KlipperScreen. It is now a thin
  outline, and Fluidd no longer draws it.
- Fan Ramp: the fan was always off on the first layer when "Full fan speed at
  layer" was set, even with "Disable fan for the first" at 0. The ramp now starts
  on the first layer. G-code changes for profiles with this combination.
- Upload to Printer Host: fixes the upload dialog forgetting the directory of the
  last upload.
- Arrange: fixes "Some objects could not be arranged" for objects whose geometry is far from
  their origin, for example STEP files imported onto a later bed, including projects saved
  that way.
- STEP Import: fixes STEP files imported onto a bed far from the origin storing the bed
  position in their geometry instead of in the instance.
- Solid Infill: fixes internal solid infill being ordered after sparse infill on the
  same layer. The fill order now matches PrusaSlicer.
- Projects from BOSS 2.9: fixes all BOSS settings being reset to their defaults when a
  2.9 project is opened, including those on single objects, parts and height ranges.
  BOSS infill patterns are kept too. A project already saved in 3.x has lost these
  values, so open the original 2.9 file again.
- Cut Connectors: fixes the holes for plugs, snaps and dowels being 0.05 mm too shallow.
  With a very small depth tolerance, a gap stayed between the parts.
- Extrusion Multiplier: the filament setting accepted 0, which gave G-code that extrudes
  nothing. The minimum is now 0.01.
- Fuzzy Skin: fixes drooping walls on bridges and steep overhangs. These walls now stay
  smooth where nothing is below them. G-code changes for fuzzy prints with such walls.

### Ported

## 3.0.0-beta1 - 2026-12-17

### Added

- Bed Names: beds can be renamed from the default "Bed 1", "Bed 2",
  making beds easy to tell apart in multi-bed print jobs.
- Bed Names: made the `bed_name` available as a filename placeholder,
  for matching exported files to the bed they came from.
- Interlaced Bridge Lines: prints bridge lines in two passes, every other line
  first, so each line cools before its neighbour lands next to it. Ported from
  CuraEngine.
- Internal Bridge Filter: chooses how many small internal overhangs get an
  internal bridge. Limited filtering adds bridges under steep slopes, reducing
  pillowing on sloped and curved top surfaces. Ported from OrcaSlicer.
- Extra Bridge Anchor Overlap: external bridges reach further into the
  inner wall than other infill, so their ends hold better. The value is a
  percentage of the perimeter width, up to one full width. Based on
  preFlight.

### Changed

- Wipe Tower Maximum Purge Speed: now PrusaSlicer's own "Maximal print
  speed" setting, which also caps the tower's sparse infill and
  perimeters. Zero turns the cap off. Presets that kept the old BOSS
  value of 90 mm/s now cap the whole tower at 90 mm/s.
- Platform Builds: macOS builds are Apple Silicon only, as a single DMG
  without a universal binary. The Linux Flatpak is x86_64 only. Intel
  Macs and ARM Linux machines get no BOSS 3.0 builds.

### Fixed

- Modifier Infill Speeds: changes to bridge and infill speeds now update the
  generated infill and prevent stale regions after a modifier changes.
- Wipe Tower Ramming: single-nozzle multi-material printers now move to the
  wipe tower for tool changes when ramming is disabled.
- Automatic Extrusion Widths: fixes infill/perimeter overlap, infill anchors and
  the support gap to the object all becoming 0 when the extrusion widths are
  left on automatic. Infill now overlaps the perimeters again, sparse infill is
  anchored, and supports keep their distance from the part.

### Ported

Every entry below already shipped in BOSS 2.9.x. These are listed as
ported to the 3.0 architecture, not as new work.

#### Infill

- Small-area Infill Flow Compensation: reduces flow on short solid-infill
  segments to avoid over-extrusion and rough surfaces.
- Configurable Bridge Density: bridge fill density from 10–120%,
  improving bridging quality and visual appearance.
- First/Top Layer Flow Ratio: independent flow control for the first
  layer and top surface, fixing poor bed adhesion or a rough top.
- CrossHatch Infill Pattern: a faster, quieter alternative to Gyroid
  that maintains strength and avoids nozzle collisions on large grid
  infills.
- Flowsnake Infill Pattern: Gosper-curve-based infill with a visually
  distinctive top/bottom surface.
- Structured Fuzzy Skin: structured noise (Perlin, Billow, Ridged
  Multifractal, Voronoi) for a more natural-looking textured surface
  compared to uniform jitter.
- Internal Solid-Fill Pattern: sets the internal solid-infill type
  independent of the top/bottom pattern, for finer control over
  internal strength.
- Narrow Solid-Infill Erosion Detection: switches narrow solid areas
  to Arachne's variable-width fill, avoiding zigzag artifacts and gaps.
- Sparse Infill Absorption: merges small sparse-infill pockets enclosed
  by solid infill, avoiding tiny, ineffective patches.

#### Perimeters / walls

- Alternate Extra Perimeter: adds one extra wall every other layer,
  for stronger prints, with fill and walls interlocking.
- External Perimeters First for Holes: controls if a hole's outer wall
  prints first, for better print quality and more accurate holes.
- Configurable Perimeter Overlap: adjusts overlap between adjacent
  walls, for finer control over wall bonding and thickness.
- Configurable Small Perimeter Threshold: controls the length below
  which the small-perimeter speed applies to a perimeter.
- Reverse Extrusion Direction on Odd Layers: alternates perimeter/infill
  direction, reducing warping and stress buildup.

#### Seams

- Aligned-Rear Seam Placement: biases the aligned seam mode toward the
  back of the model, to hide seams from view.
- Painted Seam Alignment/Blending: keeps the seam inside the area you
  paint, even across layers, instead of drifting outside it.
- Nip/Tuck (V-Notch) Seam Hiding: cuts a small notch at the seam,
  hiding start/stop blobs for less visible seams.
- Seam Visible in Preview by Default: shows seam markers in the G-code
  preview by default, so placement can be checked without an extra
  setting change.

#### Wipe tower / toolchange

- Disable Wipe Tower Ramming/Cooling: independent switches for ramming
  and cooling moves, allowing more granular control for filament
  changer setups.
- Force Wipe Tower Linear Advance Suppression: prevents pressure
  advance from being silently disabled for the rest of the print,
  PrusaSlicer's default behavior at purge points on Klipper.
- Disable Automatic Tool-Change Commands: turns off automatic emission
  of Tx commands, allowing for fully customized toolchange G-code.
- Prime Length at Start: primes the first extruder before printing
  begins, avoiding small gaps at the start of the first layer.
- Toolchange Preheat: every multi-tool printer gets it, not only the Prusa
  XL, so a tool change no longer waits for the new tool to reach
  temperature. Printers that do not understand the Prusa M104.1 command get
  a plain temperature command, and their ooze prevention cooldowns stay in
  place. Set the preheat time to 0 to turn it off.

#### Motion / Klipper

- Per-Feature Jerk, SCV, and Minimum Cruise Ratio: sets jerk, cornering
  speed, and minimum cruise ratio separately for perimeters, infill,
  bridges, and other print roles.
- Klipper Print Time Estimation: estimates print time using Klipper's
  own cornering math, instead of a generic approximation.
- Merge Klipper Velocity-Limit Commands: merges consecutive
  SET_VELOCITY_LIMIT lines, avoiding redundant commands in the G-code.
- Exclude Object for Skirt/Brim/Wipe Tower: reports skirt, brim, and
  wipe tower to Klipper without making them cancelable, so the print's
  size and bounding box stay accurate.
- Z-Hop Surface Filtering: restricts Z-hop to specific surfaces,
  improving print time while avoiding the stringing, blobs, or surface
  blemishes that disabling Z-hop everywhere would cause.

#### Filament / extrusion config

- Filament Maximum Speed: caps print speed per filament, avoiding
  speeds that the material cannot handle.
- Per-Object Extrusion Multiplier: sets flow per object, for
  fine-tuning a single part without editing the filament profile.
- Expanded Filament Type List: adds more specific filament types,
  matching the wide range of modern filament materials.

#### Misc

- Bed Number Placeholder: adds a `bed_number` filename placeholder,
  for organizing output across multi-bed print jobs.
- Zero-Padded Date/Time Placeholders: zero-pads filename values,
  keeping generated filenames sorting correctly.
- Z-Rotate on Import: rotates imported models automatically on the Z
  axis, avoiding a manual reorientation step.

#### Bugfixes

- 3D Honeycomb Infill Bridge Direction: fixes incorrect bridge
  geometry and direction over open spans.
- Arachne Duplicate Thin Wall Segments: fixes duplicate overlapping
  wall segments near the 1-to-2 bead transition.
- Auto-Arrange Nesting: restores nesting of small objects inside the
  holes of larger ones during auto-arrange.
- Modifier Bridge/Infill Speeds: fixes fill grouping so modifier
  volumes respect both bridge- and infill-speed overrides.
- Solid Infill/Perimeter Gap: fixes a gap between solid infill and the
  perimeter that weakened top layers.
- Unique Labeled Object Names: fixes duplicate labels for same-named
  objects on Klipper, which could let Cancel Object target the wrong
  one.
- Wipe Tower Divide-by-Zero: fixes invalid speed values in the G-code
  caused by dividing by a zero loading distance or speed.

### Notes

## 2.9.7 - 2026-11-02

### Added

- Exclude Object for Skirt/Brim/Wipe Tower: reports skirt, brim, and wipe tower
  to Klipper hosts such as Mainsail and Fluidd without making them cancelable,
  so the print's size and bounding box stay accurate.

### Fixed

- Flowsnake infill no longer prints as a dense, squished blob, especially at low
  density. The pattern now shows a visible lattice.
- The tooltip for the small perimeter speed setting now describes the lower and
  upper length thresholds. It no longer states the old 6.5 mm radius rule.

## 2.9.6 - 2026-06-25

### Fixed

- Modifier volumes that override bridge or infill speeds now keep their own
  fill groups, so bridge-speed overrides are respected in generated G-code.
- Arachne no longer generates duplicate overlapping wall segments for thin
  frames near the 1-to-2 bead transition.

## 2.9.6-rc1 - 2026-06-17

### Changed

- Paint-on line drawing now snaps to vertical within 15 degrees instead of 5,
  making the vertical snap easier to trigger on curved surfaces.

### Fixed

- Automatic role-specific extrusion widths now compute their default values when
  both the role width and default extrusion width are set to auto, instead of
  resolving to zero.
- Nip/Tuck seams no longer create a doubled notch on thin walls where two outer
  perimeters share a single inner perimeter. The shared inner is now split so
  each outer perimeter gets its own clean notch gap.
- 3D Honeycomb infill is now consistent between layers when "combine infill
  every N layers" is enabled. Previously the pattern drifted with the combined
  layer height and produced poor bridges.
- Fixed ooze-prevention preheat commands for first-layer tool changes. Tools
  first used after the initial tool on layer one now preheat to their
  first-layer nozzle temperature instead of their normal layer temperature.
