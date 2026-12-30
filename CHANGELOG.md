# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.3.6] - 2026-12-30

### Added

- `/api/v1/diagnostics` describes how this console stores playtime and trophies, and warns about what OpenPSApp could not read: no playtime, earned trophies with no date, games with no trophy list. It is always on and has counts and title ids only. The bug and compatibility report forms ask for it.

### Changed

- The website suggests updating a linked console until it reports a version, since a console that has not synced since v0.3.5 runs v0.3.4 or older.
- The server counts how many update checks each version gets per day, and keeps nothing else from those requests. The privacy policy, README and SYNC.md say so.
- The README's Tested firmware table shows each feature in its own column, and adds firmware 9.00 from a user's report ([#42](https://github.com/marcelorsdd/OpenPSApp/issues/42)).
- `/api/v1/debug/sources` samples game rows before system apps, so a report shows how the console stores games.

### Fixed

- Games installed from an fpkg show their trophies. Those games have no `npbind.dat` on the console, so OpenPSApp now links a game to the trophy list with the same name, ignoring case, ™, ® and punctuation, when only one list matches ([#42](https://github.com/marcelorsdd/OpenPSApp/issues/42)).
- The console app answers again after rest mode. It stopped accepting connections until it was restarted, and logged the same `accept` error ten times a second; now it logs the error once and opens its port again ([#42](https://github.com/marcelorsdd/OpenPSApp/issues/42)).

## [0.3.5] - 2026-11-30

### Added

- OpenPSApp tells you when a new version is out. The PS5 shows a notification once per version, the Profile shows a banner that opens the release notes, and the console's Account screen shows the app version. On the website, the account page shows which version your console runs and how to update. The console checks once a day and sends only its version; turn it off on the Account screen or with `"updateCheck": false`.

### Changed

- The start notification names the version and the author, for example "OpenPSApp v0.3.5 by marcelorsdd · port 7777".
- The console sends its version in the `User-Agent` header (`OpenPSApp/v0.3.5`), so the website can show it.
- Releases no longer include `openpsapp-tile.pkg`. That package is only the Media-tab icon, and `openpsapp.elf` already carries it and installs it the first time it runs, so installing the package by itself never started OpenPSApp.

## [0.3.4] - 2026-11-30

### Added

- The README lists the firmware versions OpenPSApp was tested on, and says plainly that every other version is untested. A new compatibility report form lets you tell us how it runs on yours.

### Fixed

- Trophies are counted as earned whenever the console marks them earned. OpenPSApp used to require one exact flag value and two timestamps, which not every earned trophy has, so some profiles showed 0 earned trophies for games they had played.

## [0.3.3] - 2026-11-19

### Fixed

- The Profile no longer fails with HTTP 500 on firmware whose playtime database has no `playedTimeOnConsole` column, such as 6.02 ([#18](https://github.com/marcelorsdd/OpenPSApp/issues/18)). There OpenPSApp shows the total that PSN keeps for each game, `gltTotalPlayedTime`. A missing column in the playtime database no longer causes an error: OpenPSApp uses the next column it knows, or shows no playtime.

## [0.3.2] - 2026-11-16

### Fixed

- One trophy list or image the server refuses no longer stops the whole sync. The console skips it and sends the rest, so large libraries finish syncing. The server now also accepts images up to 40 MiB, enough for 4K key art.

## [0.3.1] - 2026-11-15

### Added

- The website uses your Google or Discord picture as your profile picture when you sign in with one of them.
- While the console is still sending images, the website shows how many have arrived (in the sync badge and on the profile), and they appear as they arrive.

### Changed

- Images the console has not sent yet show the placeholder instead of a broken image.

### Security

- The console's pairing QR code puts the code in the URL fragment (`/link#code=…`), which browsers never send, so the code no longer reaches the server or its logs. The website still accepts `/link?code=…` from older consoles.

## [0.3.0] - 2026-11-15

### Added

- Privacy Policy and Terms of Service pages on the website, `/privacy` and `/terms`, linked from the footer.

### Changed

- The console uses the official server, `https://openpsapp.com`, when `server` in `config.json` is empty, so **Link account** works without editing the settings. Nothing is sent until a profile is linked.
- The website is live at [openpsapp.com](https://openpsapp.com).
- Website dependencies updated (Base UI, TanStack Query, React Hook Form) and the test runner moved to Vitest 5.

## [0.2.0] - 2026-11-14

### Added

- Cloud sync. On the PS5, **Account → Link account** shows a code and a QR code; confirm it on the website and the console sends its profile, games, playtime, trophies and images on start, every 15 minutes, within about a minute after a change, and on **Sync now**. One console per account. Off until `server` is set in `config.json`.
- The payload's own HTTPS client, built on Mbed TLS 3.6.7, which trusts only the ISRG Root X1 and X2 certificates.
- The website (`web/`): sign-in, profile, trophies, game pages, search, account settings, and linking a console by typed code or camera QR scan.
- `contract/` (MIT) with the API, pairing and sync types, and [`SYNC.md`](SYNC.md), which documents everything the console sends.
- `core/`, the logic shared by the console UI and the website.
- `licenses.txt` with every bundled third-party license, served by the console at `/licenses.txt`.
- A new logo: a trophy inside an open ring.
- `make -C payload sdk`, which downloads ps5-payload-sdk v0.45 and checks its SHA-256.
- libFuzzer targets for every payload parser (`make -C payload fuzz`), run weekly in CI.
- Contributor docs (CONTRIBUTING, ARCHITECTURE, SECURITY, Code of Conduct and a README per area), CI, CodeQL, dependency review, OpenSSF Scorecard, Dependabot, and a release workflow with reproducible artifacts, SHA-256 sums and build provenance.

### Changed

- The README is now a user guide; build and development docs moved to CONTRIBUTING.md and the area READMEs.
- npm workspaces for `contract`, `core`, `ui`, `web` and `tile`, with one lockfile and root scripts (`build`, `dev:*`, `test`, `typecheck`, `lint`, `format`).
- ESLint, Prettier, EditorConfig and clang-format, applied to the whole codebase.
- The console UI imports its shared helpers from `@openpsapp/core`.
- API errors are snake_case codes: `{"error":"<code>"}`.
- The payload Makefile finds `llvm-config` on Linux too.
- The tile builder is `tile/builder/OpenPSAppTile.csproj`, and its .NET SDK image is pinned by digest.

### Removed

- The console UI's cloud mode. Clerk is no longer bundled in the ELF.

### Security

- `POST /api/v1/games/:id/hide` and `/unhide`, and every cloud action, require the `X-OpenPSApp: 1` header.
- Linking, unlinking and syncing work only from the console itself (loopback, with a matching `Host` header).
- Each connection has a 10 second request deadline.
- The payload answers only requests addressed to `localhost` or an IP address (`403 bad_host`), which blocks DNS rebinding from websites on your network.
- Fixed an integer overflow in the HTTPS client's chunked-response parser.
- A malformed timestamp in console data can no longer stop the sync thread.
- `cloud.json` is created with mode 0600, and CA certificate parse errors are checked.

### Fixed

- The host tests build on Linux.
- `+` in a URL path is no longer read as a space.
- Images that cannot be read are retried on the next sync instead of being marked as sent.
- Unlinking no longer waits for the network.
- The progress bars on the Trophies page line up across games.

## [0.1.0] - 2026-11-10

### Added

- Playtime per game and trophies, read from the console's files and shown in a web UI served by the payload on port 7777.
- A Media-tab tile, installed on the first run, that opens the UI.
- Trophy lists with filters, sorting and hidden trophies you can reveal one at a time.
- Hiding games from the lists and totals.
- Recent trophies per game and game key art.
- A monthly recap and a trophy timeline.
- The UI follows the console language, with English, Portuguese (Brazil) and Spanish, and a language picker. Console notifications are translated too.
- Diagnostic endpoints, off by default (`"debug": true`).
- Builds take their version from the git tag.

[Unreleased]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.3.6...HEAD
[0.3.6]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.3.5...v0.3.6
[0.3.5]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.3.4...v0.3.5
[0.3.4]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.3.3...v0.3.4
[0.3.3]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.3.2...v0.3.3
[0.3.2]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.3.1...v0.3.2
[0.3.1]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.3.0...v0.3.1
[0.3.0]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/marcelorsdd/OpenPSApp/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/marcelorsdd/OpenPSApp/releases/tag/v0.1.0
