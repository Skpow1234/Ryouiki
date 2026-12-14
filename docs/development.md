# Ryouiki - Local development

How to build, test and run Ryouiki locally. The commands assume the project
has a `CMakeLists.txt` (see [architecture.md](architecture.md) for the layout). As of
v0.3.0 (M2) the core is the region registry + hit test + focus cycle + mouse path; the commands below are the
ones that were actually run (in Podman; see [Verified (M2)](#verified-m2), [Verified (M1)](#verified-m1) and
[Verified (M0)](#verified-m0) for what was and was not run).

CMake options: `RYOUIKI_WARNINGS_AS_ERRORS` (default OFF; CI turns it ON for gcc),
`RYOUIKI_BUILD_TESTS` and `RYOUIKI_BUILD_EXAMPLES` (default ON only when Ryouiki is the
top-level project, so consumers that embed it build just the library).

## Quick start (this repo only)

Clone only this repo; nothing else is needed. The core has no dependencies, so
nothing is fetched by default.

```powershell
git clone https://github.com/Skpow1234/Ryouiki.git
cd Ryouiki

# native gcc (MinGW)
cmake -S . -B build-win -G "MinGW Makefiles"
cmake --build build-win
ctest --test-dir build-win -L unit --output-on-failure

# native MSVC (Developer PowerShell for VS)
cmake -S . -B build-msvc
cmake --build build-msvc
ctest --test-dir build-msvc -L unit -C Debug --output-on-failure

# Podman (Linux, gcc)
podman build -t ryouiki-dev -f Containerfile .
podman run --rm -it -v "${PWD}:/work/Ryouiki" -w /work/Ryouiki ryouiki-dev bash
# inside: cmake -S . -B build-linux -G Ninja && cmake --build build-linux && ctest --test-dir build-linux -L unit --output-on-failure
```

Use a separate build folder per environment (`build-win`, `build-linux`,
`build-msvc`) so CMake caches do not clash.

### Verified (M0)

Run inside the `ryouiki-dev` image (gcc 15, build trees in `/tmp` so the mounted repo stays clean):

```powershell
podman build -t ryouiki-dev -f Containerfile .
# Debug + -Werror (the CONTRIBUTING.md command, build dir moved to /tmp)
podman run --rm -v "${PWD}:/work/Ryouiki" -w /work/Ryouiki ryouiki-dev bash -c "cmake -S . -B /tmp/b -G Ninja -DRYOUIKI_WARNINGS_AS_ERRORS=ON && cmake --build /tmp/b && ctest --test-dir /tmp/b --output-on-failure"
# Release + -Werror
podman run --rm -v "${PWD}:/work/Ryouiki" -w /work/Ryouiki ryouiki-dev bash -c "cmake -S . -B /tmp/br -G Ninja -DCMAKE_BUILD_TYPE=Release -DRYOUIKI_WARNINGS_AS_ERRORS=ON && cmake --build /tmp/br && ctest --test-dir /tmp/br -L unit --output-on-failure"
# AddressSanitizer + UndefinedBehaviorSanitizer
podman run --rm -v "${PWD}:/work/Ryouiki" -w /work/Ryouiki ryouiki-dev bash -c "cmake -S . -B /tmp/bs -G Ninja -DCMAKE_BUILD_TYPE=Debug -DRYOUIKI_WARNINGS_AS_ERRORS=ON -DCMAKE_C_FLAGS='-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer' && cmake --build /tmp/bs && ctest --test-dir /tmp/bs --output-on-failure"
```

All three pass (70 CTest entries: 69 unit test cases plus the example run). The Windows
(MSVC) job in `.github/workflows/ci.yml` was **not** run locally: there is no native C
compiler on the development host, so native Windows/MSVC is only covered by CI.

Run the headless example (prints a hit-test table and an ASCII map, no terminal needed):
`/tmp/b/hit_table` inside the container.

### Verified (M2)

The same three configurations (Debug `-Werror`, Release `-Werror`, ASan+UBSan; commands under Verified (M0)) were run for v0.3.0:
each reports `100% tests passed, 0 tests failed out of 184` (122 from M0/M1 + 61 mouse/skip unit cases in
`mouse_focus_at`, `mouse_event`, `mouse_skip`, `mouse_enabled`, `mouse_signal` and `focus_skip` + the
`example.click_to_focus` run). Temporarily removing the skip check from `ryouiki_focus_at` or from next/prev (on a
throwaway copy) made unit tests fail, so the tests detect that class of bug. **Not run locally:** native
Windows / MSVC (CI `windows-msvc` job only), clang, 32-bit, and anything with a real terminal or mouse:
the click example is a scripted simulation with Ryouiki's own event struct, so click-to-focus on Windows
Terminal is **not** verified.

Run the scripted click example (prints every click, the resulting focus and the blur/focus events):
`/tmp/b/click_to_focus` inside the container.

### Verified (M1)

The same three configurations (Debug `-Werror`, Release `-Werror`, ASan+UBSan; commands above) were run for v0.2.0:
each reports `100% tests passed, 0 tests failed out of 122` (70 from M0 + 51 focus unit cases in
`focus_set`, `focus_cycle`, `focus_removal`, `focus_signal` and `property_focus` + the
`example.focus_two_widgets` run). Mutating the focus successor logic made the focus tests fail, so the
tests do detect that class of bug. **Not run locally:** native Windows / MSVC (CI `windows-msvc`
job only), clang, 32-bit. The focus example is scripted (a tiny own key enum, no terminal); no real
keyboard was exercised.

Run the scripted focus example (prints every Tab / Shift+Tab and the blur/focus events):
`/tmp/b/focus_two_widgets` inside the container.

---

## Dependencies

See [relations.md#requires](relations.md#requires). Summary: the core requires nothing;
Chakai is an optional dependency of the optional target `ryouiki_chakai`.

By default (`RYOUIKI_WITH_CHAKAI=OFF`) nothing is fetched. With the option ON, Chakai is
fetched by git tag via CMake FetchContent (planned `cmake/Dependencies.cmake`):

```cmake
# cmake/Dependencies.cmake  (only evaluated when RYOUIKI_WITH_CHAKAI=ON)
include(FetchContent)
set(CHAKAI_TAG "main" CACHE STRING "Chakai git tag to fetch (use a vX.Y.Z tag once released)")
FetchContent_Declare(chakai
  GIT_REPOSITORY https://github.com/Skpow1234/Chakai.git
  GIT_TAG        ${CHAKAI_TAG})
FetchContent_MakeAvailable(chakai)   # provides Chakai::chakai
```

- `CHAKAI_TAG` is the CACHE variable that pins the version. Min required: v0.1.0 (M0).
- Bootstrap rule: until the first Chakai tag exists, the default pin is `main` (temporary; switch to the tag as soon as it exists).
- Enable the optional target: `-DRYOUIKI_WITH_CHAKAI=ON` (default OFF).

---

## Working on several repos at once

The Foundation folder is only a local convenience for having repos side by side;
nothing in this repo requires it.

To build against a local Chakai checkout instead of the fetched tag, use CMake's
built-in override (only meaningful with `RYOUIKI_WITH_CHAKAI=ON`):

```powershell
# native
cmake -S . -B build-win -G "MinGW Makefiles" -DRYOUIKI_WITH_CHAKAI=ON -DFETCHCONTENT_SOURCE_DIR_CHAKAI=../Chakai

# inside Podman (mount the parent folder: -v <Foundation>:/work)
cmake -S . -B build-linux -G Ninja -DRYOUIKI_WITH_CHAKAI=ON -DFETCHCONTENT_SOURCE_DIR_CHAKAI=/work/Chakai
```

Offline: add `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` together with the override.

Keep personal overrides in `CMakeUserPresets.json` (gitignored):

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "local-chakai",
      "generator": "MinGW Makefiles",
      "binaryDir": "${sourceDir}/build-win",
      "cacheVariables": {
        "RYOUIKI_WITH_CHAKAI": "ON",
        "FETCHCONTENT_SOURCE_DIR_CHAKAI": "../Chakai"
      }
    }
  ]
}
```

Release flow: tag the upstream (Chakai) -> bump `CHAKAI_TAG` here -> run the integration tests.

---

## Standalone mode

Everything in the core works alone: clone, configure, `ctest -L unit`. No upstream is
needed for the core, so there are no fakes and no network access.

| Tier (CTest label) | Tests | Needs |
|--------------------|-------|-------|
| `unit` | v0.1.0 (M0): registry add/remove/clear/errors, hit tests, overlap policy, integer edges, seeded randomized property test against a brute-force model, version macros, and the headless `examples/hit_table.c` run. v0.2.0 (M1): focus set/get (`focus_set.c`), next/prev/wrap (`focus_cycle.c`), removal and clear (`focus_removal.c`), blur/focus signaling and re-entrancy (`focus_signal.c`), seeded randomized focus test against a brute-force model (`property_focus.c`) and the headless `examples/focus_two_widgets.c` run (`tests/*.c`; one CTest entry per `TEST(...)` case, named `<file>.<case>`). v0.3.0 (M2): focus at a point and boundaries/z-order (`mouse_focus_at.c`, with a seeded randomized test against a brute-force model), the click handler (`mouse_event.c`), skipped-region fall-through (`mouse_skip.c`), the mouse-disabled no-op (`mouse_enabled.c`), click blur/focus ordering and re-entrancy (`mouse_signal.c`), the skip flag on the keyboard path (`focus_skip.c`, with a seeded randomized next/prev test against a brute-force model) and the headless `examples/click_to_focus.c` run. Nothing in the unit tier needs a real mouse | Nothing: no terminal, no network, no fakes |
| `integration` | (planned, deferred until Kuchi/Chakai expose mouse events) a real Chakai app routing keys/mouse through the optional glue; the M1 `examples/focus_two_widgets.c` is headless and runs as a `unit` test | `RYOUIKI_WITH_CHAKAI=ON` and a real tty |

### Fakes

| Fake | Replaces upstream behavior | Minimal subset | Planned path |
|------|----------------------------|----------------|--------------|
| none | - | - | - |

There is no upstream behavior to fake; the optional Chakai glue is covered by the `integration` tier.

What it offers downstream (informational, not a promise): a pure geometry/focus core that
consumers can unit-test headlessly, with no terminal.

Cannot run in a plain container: the `integration` example (needs a real tty and Chakai);
click-to-focus checks on Windows Terminal.

---

## Podman

Run from the root of this repo in PowerShell. The parent folder is mounted so
sibling projects are visible at `/work/<Name>` (needed only for the local override flags).

```powershell
# one-time: build the image
podman build -t ryouiki-dev -f Containerfile .

# start a shell in the container (repo + siblings mounted)
podman run --rm -it -v "$((Resolve-Path ..).Path):/work" -w /work/Ryouiki ryouiki-dev bash

# inside the container (core only)
cmake -S . -B build-linux -G Ninja
cmake --build build-linux
ctest --test-dir build-linux -L unit --output-on-failure

# optional: with the Chakai glue, using a local checkout
cmake -S . -B build-linux -G Ninja -DRYOUIKI_WITH_CHAKAI=ON -DFETCHCONTENT_SOURCE_DIR_CHAKAI=/work/Chakai
```

If the mount is empty, run `podman machine start` first and make sure the repo
is under a folder shared with the Podman machine (`C:\Users\...` by default).

Ryouiki is geometry/focus logic and is mostly testable without a terminal.

---

## Native Windows (gcc / MSVC)

Install a gcc toolchain (WinLibs build of MinGW-w64):

- Download: <https://winlibs.com/> (pick a UCRT, POSIX threads build)
- Or with winget: `winget install BrechtSanders.WinLibs.POSIX.UCRT`
- Alternative: MSYS2, <https://www.msys2.org/>

Open a new terminal so `gcc` is on `PATH`, then:

```powershell
gcc --version
cmake -S . -B build-win -G "MinGW Makefiles"
cmake --build build-win
ctest --test-dir build-win -L unit --output-on-failure
```

MSVC is also supported (see [tech-stack.md](tech-stack.md)); use the
"Developer PowerShell for VS" and `cmake -S . -B build-msvc`.
