# AI Agent Instructions

- `README.md` is an AI-only handoff document, not user-facing game copy. Keep
  it current when architecture, save format, build commands, or release state
  changes. The game is private and single-user; do not add promotional or
  public-facing docs unless requested.
- Before editing, inspect `git status`, the current source, and relevant tests.
  The worktree may contain user work; never discard or overwrite it casually.
- Firmware and simulator must share gameplay logic. Put hardware substitutes
  behind `IDLEATOM_SIMULATOR`; do not duplicate game rules in Python.
- Rapid development policy (user instruction, 2026-12-24): save migration and
  backward compatibility are not required. Save layouts may change without
  migration readers. Validate current-format round trips and safely reject
  incompatible records. Consult README.md and source for current save versions.
- After a code slice, run its narrowest test first, then the firmware build and
  affected suites. The simulator is a host test target, not evidence of real
  ESP32 timing or radio behavior.
- Never upload firmware, erase NVS, or start serial recording unless the user
  explicitly asks. Device save export is read-only but requires firmware with
  the `v` command and exclusive serial-port access.
- Generated assets: edit source art/map JSON/Tiled inputs, then use the matching
  preparation/build script and regenerate `src/woodland_assets.h` or
  `src/cave_map.h`. Avoid hand-editing generated headers.
- For refactoring, extract one cohesive module at a time and retain the tests
  that protect its behavior. Avoid broad formatting or unrelated cleanup.