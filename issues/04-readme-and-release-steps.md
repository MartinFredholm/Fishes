# 04: README and release steps
Depends on: 02, 03
Covers: R21, R22

## What to build
The friend-facing README and `docs/releasing.md`. See `docs/spec.md` for the content of each.

1. Take one still screenshot of the app running, scale it to at most 1500 px wide, and commit it under `docs/`.
2. Write the README for friends (R21). Check the Gatekeeper steps and the quarantine-removal command against the macOS on this Mac, by downloading the `.zip` through a browser and following the README word for word.
3. Write `docs/releasing.md` with the steps of R22, using the actual commands and targets from issues 01–03.

## Acceptance criteria
- [ ] The README covers every item of R21 and does not include build instructions.
- [ ] The screenshot is at most 1500 px wide and is shown in the README.
- [ ] Following the README from a browser download, the app opens on this Mac after the described approval. The fallback command also works.
- [ ] `docs/releasing.md` lists the R22 steps in order, with commands that run as written.
- [ ] Both documents are approved by you.
