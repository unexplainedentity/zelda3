# Legal: what may and may not go into this repository

## Never commit

- **ROM files**: `zelda3.sfc`, `zelda3.smc`, or any other ROM. Already in `.gitignore`.
- **Data extracted from the ROM**: `zelda3_assets.dat`, `assets/dialogue*.txt`, generated images, sounds and tables under `assets/`. Already ignored by upstream.
- **Save files and states**: `saves/sram.dat`, `saves/*.sav` (except upstream's own `saves/ref/`).
- **Speech logs and dialogue dumps**: `access_speech.log`, `--access-dump-dialogue` output. They contain game text.
- **Game text** in code, docs, tests or issues beyond short UI labels and names of items, places and characters. Refer to messages by id (for example "message `0x186`"), not by content.
- **Third-party binaries** other than what the build downloads itself (SDL2, Prism are fetched by CMake into `build/`).

## Licenses

| Component | License | Notes |
|---|---|---|
| zelda3 port (upstream code) | MIT (`LICENSE.txt`) | Includes LakeSnes (MIT) and a stripped Opus decoder (BSD, text in `LICENSE.txt`) |
| Accessibility mod (`src/access/`, `tools/`, `docs/`, `CMakeLists.txt`) | MIT, same as upstream | |
| Prism (`prism.dll`) | MPL-2.0 | Unmodified prebuilt release, linked dynamically. Its `NOTICE` and `LICENSES/` are copied next to the exe as `prism-NOTICE` and `prism-LICENSES/` and must ship with any release. |
| SDL2 (`SDL2.dll`) | zlib | Official prebuilt release |

The alphabet table in `src/access/text_decode.c` is ported from upstream's `assets/text_compression.py` (MIT).

## Distribution

A release of the mod may include the exe, `prism.dll`, `SDL2.dll`, the license files above, `zelda3.ini` and the docs. Players supply their own ROM and run the asset extraction themselves, as with upstream.

## Open items

- Decide the copyright line for the mod's own files when the first release is made.
- **Bug reports (planned):** the player docs must say that `access_speech.log` contains game text and is sent privately. The planned `zelda3.log` holds no game text and may be attached publicly (`ARCHITECTURE.md`, "Player builds and logging").
