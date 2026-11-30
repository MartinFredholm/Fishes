# 03: User settings file
Depends on: 01
Covers: R11, R12, R13, R14, R16

## What to build
Add user settings, read once at startup from `~/Library/Application Support/Fishes/settings.txt`. See the spec for the list of settings, the parsing rules, the starting ranges and the key names.

- Add a raylib-free settings module that works on text, not files. It contains:
  - a settings table: key, default, minimum, maximum and comment for each user setting
  - the parser
  - the defaults text
  - applying settings to the parameter set from 01 and to the `LayoutParams`
- The config holds the table's values.
- At startup, read the file. If it's missing, create the folder and write the defaults text. If it can't be read or written, run on the defaults. Use the result for the layout and the parameter set.
- The shark sight range sets both the hunting and the steering sight range.

## Interfaces
- **Parse:** settings text in, `{values, warnings}` out. Each warning is one line of plain text that names the key and says what was corrected and to what. Issue 04 shows the warnings and writes them into the file.

## Acceptance criteria
- [ ] Unit tests, with a settings table built in the test:
  - the defaults text holds every key with a comment giving its meaning, unit and range, and it parses to the defaults with no warnings (R12)
  - each parsing rule in R13: comments and blank lines, whitespace, a missing key, an unknown key, an unparseable value, a non-integer fish cap, out of range on both sides, a repeated key
  - applying settings changes only the named values, and the shark sight range reaches both hunting and steering (R14)
- [ ] One test checks that the config's own defaults text round-trips with no warnings.
- [ ] The build passes and all tests pass.
- [ ] With no settings file, starting `fishes` creates it with the defaults (R16, checked by hand).
- [ ] Changing `fish_cap` or `separation` in the file changes the app at the next start (R16, checked by hand).
