# Changelog

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow [Semantic Versioning](https://semver.org/).

## [Unreleased]

## 0.9.0 - 2026-12-27

### Added

- Linux x64 and Windows x64 builds. They pass the automated tests and have not been tried in PixInsight yet.
- Automated builds and tests on the three systems.
- Packages for the three systems. Modules downloaded from GitHub Actions are packaged only if their origin on `main` is verified.

### Changed

- Every build uses the public PCL 2.16 release. PixInsight does not need to be installed to compile the module.
- Tied line candidates are always taken in the same order, so all systems find the same trails.
- The installation steps ask to restart PixInsight right after installing.

## 0.8.0 - 2026-12-26

### Added

- Automatic detection of straight trails in registered frames, with optional validation at full resolution.
- Visual review in green or RGB, sessions that can be resumed and CSV export.
- Composite, trail layer and editable mask in new views, with the real color of each trail.
- Alignment check between the frames, the integration and the processed image.
- English and Spanish interface.
