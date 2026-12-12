# Ryouiki - Tech stack

## Tech stack

| Choice | Recommendation |
|--------|----------------|
| Language | **C17** |
| Build | CMake target `ryouiki` (static), exported as `Ryouiki::ryouiki`; optional `ryouiki_chakai` (`RYOUIKI_WITH_CHAKAI`, default OFF) |
| Containers | Podman (Linux gcc image via `Containerfile`); see [development.md](development.md) |
| Test | Hit-test unit tests; focus cycle tests |
| Deps | Core: none. Optional deps are fetched by tag via CMake FetchContent (see [development.md](development.md)) |
| Requires | See [relations.md#requires](relations.md#requires) |
