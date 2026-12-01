# 04: README and release steps for the saver
Depends on: 02, 03
Covers: R17, R18

## What to build
- **README:** a section on installing the saver from the release zip, approving it the first time, and removing it. The approval steps follow the Gatekeeper finding recorded in `handoffs/01.md`. This resolves the spec's deferred decision.
- **`docs/releasing.md`:** add the saver steps:
  - run `saver_probe` three times (R4–R6)
  - install the built saver and look at the thumbnail and full screen
  - the CPU check after dismissal (R7)
  - the settings check (R8)

## Acceptance criteria
- [ ] R17: a copy of the built zip, quarantined as a browser download would be, followed through the README step by step. The saver appears in System Settings → Screen Saver, the thumbnail shows fish, and the Preview button and the real screensaver show the full-screen saver.
- [ ] The README's removal steps remove the saver, which then no longer appears in System Settings.
- [ ] Every step added to `docs/releasing.md` was run once, as written.
