# Changelog entries

Rules for entries in `CHANGELOG.md` on the `release-notes` branch.

- Lead with the feature name, then a colon: `Feature Name: description.`
- Describe the feature as a fact, not an instruction: "caps print speed", not
  "cap the print speed".
- State the real user-facing payoff. Cut generic filler bolted on for its own
  sake ("for better performance", "for a tuned setup"). A genuine, specific
  tradeoff is fine and worth keeping (e.g. "improving print time while
  avoiding stringing" is a real tradeoff; "improving efficiency" is not).
- Don't restate the name in the description. If the name already says
  everything ("Filament Maximum Speed"), a short factual clause is enough
  ("caps print speed per filament, avoiding speeds the material cannot
  handle"). Do not add a sentence that repeats the name.
- Vary sentence construction across entries. Don't open every bullet the
  same way (e.g. not everything needs to start with "a" or "an").
- Name the actual bug fixed for bugfix entries, not the technical
  implementation. "Fixes duplicate firmware labels for same-named objects,
  which could let Cancel Object target the wrong one", not "fixes label
  lookup to use ObjectID instead of a stale pointer".
- Mention where a feature was ported from (`Ported from OrcaSlicer/...`)
  only when it adds real context, and put it at the end, not leading.
- Verify the feature's actual behavior against its source or tests before
  writing the entry. Do not guess from the branch or option name. A name like
  "Preheat All Toolchangers" can be misleading about what the option
  actually does.
