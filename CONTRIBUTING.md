# Contributing

Thanks for wanting to help. Here is the short version.

1. **Open an issue first.** Describe the bug or idea so we can agree on the approach before you spend time on code.
2. **Keep pull requests small.** One change per PR is easier to review and faster to merge.
3. **Use conventional commits.** For example `fix: handle empty input` or `feat: add dark mode`. PR titles should follow the same style.
4. **Run the project's checks** (see Development below) before you push.
5. **Be kind.** Everyone here follows the [Code of Conduct](CODE_OF_CONDUCT.md).

## Development

The ROM is built with **GBDK-2020 4.4.0** and GNU Make. Python 3 is used to regenerate the font masks.

```sh
# Build build/BalatroPocket.gb (GBDK_HOME defaults to /opt/gbdk)
make GBDK_HOME=/path/to/gbdk

# Regenerate src/font_masks.h from tools/bake_font.py
python3 tools/bake_font.py
```

There is no automated test suite. Test your change by playing the built ROM in a Game Boy (Color) emulator, and mention what you tried in the PR. Game rules live in `src/game.c`, the table in `src/table.c`, and menus and title art in `src/menus.c`.

Found a security problem? Please do not open a public issue. See [SECURITY.md](SECURITY.md).

By contributing, you agree that your contribution is dual licensed as MIT OR Apache-2.0 (see [LICENSE-MIT](LICENSE-MIT) and [LICENSE-APACHE](LICENSE-APACHE)), without any additional terms or conditions.
