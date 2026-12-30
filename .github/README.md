# PrusaSlicer (BOSS)

BOSS, short for "Best of SuperSlicer", is a fork of
[PrusaSlicer](https://github.com/prusa3d/PrusaSlicer). It adds features and fixes that PrusaSlicer
does not have. Some are ported from SuperSlicer, OrcaSlicer, preFlight and CuraEngine, and others
are BOSS's own.

Each BOSS version is a PrusaSlicer version with the BOSS features on top.

## Download

| Download | For |
|---|---|
| [Stable](https://github.com/mjonuschat/PrusaSlicer/releases/latest) | Everyday printing |
| [Beta](https://github.com/mjonuschat/PrusaSlicer/releases?q=prerelease%3Atrue+-tag%3Anightly) | Testing the next version. Skip it if Stable is newer |
| [Nightly](https://github.com/mjonuschat/PrusaSlicer/releases/tag/nightly) | The newest features and fixes, before they are released |

There are builds for Windows, macOS and Linux. The Linux builds are Flatpak files. Install one with
`flatpak install --user <file>`.

On macOS, BOSS 3 needs Apple Silicon. On Linux, it needs x86_64. For an Intel Mac or ARM Linux, use
BOSS 2.9. The two versions keep their settings in separate folders.

## Main features

The [changelog](https://github.com/mjonuschat/PrusaSlicer/blob/release-notes/CHANGELOG.md) has the
full list and says which version added what.

**Walls and seams**

- Hide the seam in a small notch, or keep it inside the area you painted.
- Add an extra wall on every other layer, so that infill and walls interlock.
- Print outer walls first, but keep the normal order for small holes, so they stay accurate.
- Set how much neighboring walls overlap.

**Infill and bridges**

- CrossHatch and Flowsnake infill patterns.
- Less flow on short infill lines, for smoother top surfaces.
- Separate flow for the first layer and the top surface.
- Bridge density, interlaced bridge lines and deeper bridge anchors.
- Fuzzy skin with structured noise patterns, such as Voronoi.

**Klipper**

- Print time estimates that use Klipper's cornering math.
- Jerk, square corner velocity and minimum cruise ratio for each type of line.
- Skirt, brim and wipe tower reported to Exclude Object, without making them cancelable.
- Profiles for VORON printers.

**Multi-material**

- Turn wipe tower ramming, cooling moves and automatic tool change commands on or off separately.
- Preheat the next tool on every multi-tool printer.

**Beds, objects and painting**

- Name beds, and use the name in file names.
- Lock objects or whole beds in place.
- Draw straight lines with the paint tools.

## Building from source

The `boss` branch is only the base of BOSS 3. **It does not contain the features above.** Each
feature or fix has its own `feature-*` or `bugfix-*` branch, and a complete build merges them all
onto `boss`.

| Branch | Contents |
|---|---|
| `boss` | PrusaSlicer 3 with the BOSS build system |
| `feature-*`, `bugfix-*` | One feature or fix each |
| `boss-legacy` | BOSS 2.9.x, complete |

To build a complete version, check out the `nightly` tag or the tag of a
[release](https://github.com/mjonuschat/PrusaSlicer/releases). Then run:

```bash
cmake -P build.cmake
```

This builds the dependencies first, which takes a while. See the
[PrusaSlicer build guide](../doc/Build.md) for the tools you need.

## Credits

BOSS is not affiliated with Prusa Research. Please do not report BOSS problems to them.

BOSS builds on the work of PrusaSlicer, Slic3r, SuperSlicer, OrcaSlicer, Bambu Studio, preFlight and
CuraEngine, and of the people who contributed to them.

## License

BOSS is licensed under the [GNU Affero General Public License, version 3](../LICENSE), like
PrusaSlicer.
