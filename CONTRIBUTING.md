# Contributing

Thanks for your interest in contributing to **catholic-formation**.

## Before you start

- Keep changes focused and consistent with the existing project style.
- For bugs or feature requests, open an issue with clear reproduction steps or context.

## Development setup

Requirements:
- Qt 6.5+ (Core, Gui, Widgets, Qml, Quick, QuickControls2, QuickDialogs2, Sql, PrintSupport)
- CMake 3.21+
- Ninja (recommended)
- C++17 compiler
- zlib

## Build

```bash
cmake --preset dev
cmake --build --preset dev
```

## Test

```bash
ctest --preset dev --output-on-failure
```

## Code style

- Format C++ code with `clang-format` (configuration in `.clang-format`).
- Prefer small, reviewable pull requests.
- Update documentation/changelog when behavior or workflows change.

## Pull requests

- Describe what changed and why.
- Include screenshots for UI changes when relevant.
- Make sure the project builds and tests pass before opening the PR.
