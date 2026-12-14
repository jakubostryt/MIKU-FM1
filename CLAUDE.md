# CLAUDE.md

Fork of Miku-FM (MichaelAPerry/MIKU-FM1, GPL-3.0), itself built on Dinghy (zvenson, GPL-3.0): alternative firmware for the M-VAVE FM-1 (JieLi AC791N / AC79). Everything is GPL-3.0; keep the credit to Miku-FM and Dinghy near the top of any README.

The user writes Czech; reply in Czech. Code, comments and commit messages stay in English.

Read `docs/FM1_NOTES.md` first: hardware and controls, architecture, build chain, pitfalls, licensing, and the state of the NSX-39 work. It marks what is verified and what is not; do not present unverified items as fact.

## Build and test

- Native tests (66, all passing at commit dd02f12): `cmake --build build-native -j2 && ctest --test-dir build-native`. If `build-native/` is missing, configure it with `cmake -S . -B build-native`. `ctest` does NOT rebuild: always run the build first. Needs `python3-pil` and `python3-numpy`.
- The device firmware (`.fwsc`, `miku-fm-app.bin`) is built by `native/build.sh`, which needs the JieLi toolchain and the AC79 SDK. The SDK is on Gitee and answers 401 without an account, so it has NOT been built locally. Use GitHub Actions, workflow "Build and attest firmware" (`release.yml`, manual run, about 2.5 min), download the artifact, check `sha256sum -c SHA256SUMS`, then open the `.fwsc` in the emulator (https://joakimeriksson.github.io/fm1-emu/, "Open .fwsc...").
- Flashing a real FM-1 has not been tried yet.

## Rules that already cost time

- `native/dinghy.c` is a unity build that `#include`s the other `.c` files: new statics and macros need unique prefixes (`nsx_`, `NSX_`).
- A new source directory must be added to `native/build.sh`, or the workflow will not package it.
- `tests/test_native_midi_in.py` extracts a region of `dinghy.c` and compiles it with a stub; if you change a function in that region (for example `vmora`), update the stub too.
- `tests/test_mora_voice.c` draws its stress sequence from the first 73 morae on purpose. The voice saturates on a legato jump to "u" at note 96, velocity 117 (reproduces with the original table too). Known upstream limit, voice not retuned.
- Hold gestures (button + knob) cannot be tried in the emulator; they work on the device. Prefer controls that work with clicks and knob turns alone.
- Never paste file contents into a shell. `build-native/` is excluded locally in `.git/info/exclude`; do not commit it.

## Git

Commit as `jakubostryt <jakubostryt@users.noreply.github.com>`. Push with `git push origin main` (Git Credential Manager opens a browser login on Windows). Do not ask the user for tokens or passwords.

## Licensing

Code: GPL-3.0. Character art falls under the Piapro Character License and is not GPL. Do not use Yamaha or Gakken marks (NSX-39, Pocket Miku, Vocaloid, eVocaloid) in names or promotion; a descriptive mention in the README is fine. Do not draw known characters.
